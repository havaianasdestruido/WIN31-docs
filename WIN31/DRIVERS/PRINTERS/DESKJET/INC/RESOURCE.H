/*
 * $Revision:   1.12  $
 *
 *     $Date:   12 Jan 1990 13:01:40  $
 *
 *   $Author:   robinm  $
 *
 *  $Logfile:   V:/deskjet/inc/vcs/resource.h_v  $
 *
 *      $Log:   V:/deskjet/inc/vcs/resource.h_v  $
 * 
 *    Rev 1.12   12 Jan 1990 13:01:40   robinm
 * 
 * 	Replaced old deskjet paper source device caps flags with new LJ ones
 * 
 *    Rev 1.11   03 Oct 1989 16:46:54   steved
 * 
 * 	Changes to put cartridge fonts back in resource file as PCM files.
 * 
 *    Rev 1.10   05 Sep 1989 15:50:42   robinm
 * 
 * 	Change structure member orient to dm.dmOrientation
 * 	Change structure member tray to dm.dmDefaultSource
 * 	Change structure member DeviceName to dm.dmDeviceName
 * 
 *    Rev 1.9   31 Aug 1989 13:28:38   robinm
 * 
 * 	Redfined and undefined envelope feed flags
 * 
 *    Rev 1.8   22 Aug 1989 16:44:52   steved
 * 
 * Added SOFTFONTS_ENABLED definition to file instead of makefile
 * 
 *    Rev 1.7   16 Aug 1989 16:44:26   steved
 * 
 * 	Added defines for different memory configurations of DeskJet and
 * 	DeskJet PLUS.
 * 
 *    Rev 1.6   29 Jul 1989 12:31:02   robinm
 * 
 * 	Added txwhite field to DJDEVMODE structure
 * 
 *    Rev 1.5   26 Jul 1989  9:15:10   robinm
 * 
 * Added fields to DJDEVMODE, Reduced MAXPRINTERS, enabled softfonts
 * 
 *    Rev 1.4   17 Jul 1989  8:18:18   robinm
 * 
 * 	Added defintions from hppcl driver (lots of them)
 * 
 *    Rev 1.3   13 Jul 1989 11:48:44   robinm
 * 
 * 	Added lots of defines from HPPCL driver and changed structure
 * 	definitions
 * 
 *    Rev 1.2   07 Jul 1989  7:53:38   robinm
 * 
 * 	Changed DEVMODE to DJDEVMODE
 * 
 *    Rev 1.1   13 Jun 1989 10:08:48   steved
 * 
 * 	Added defines for DeskJet (0) and DeskJet PLUS (1).
 * 
 *    Rev 1.0   18 Feb 1989 15:28:34   steved
 * 
 * 	This is the A.01.01 release of the DeskJet driver.  This
 * 	will be the starting point for the DeskJet PLUS driver.
 */

#ifdef WINDOWS_30
#include <drivinit.h> 
#endif

/*  Compiler switches.
 */
#define SOFTFONTS_ENABLED
#define DIALOG_MESSAGES

/* Logical font constants */
#define DEFAULT_PITCH         0
#define FIXED_PITCH           1
#define VARIABLE_PITCH        2

/* GDI font families. */
#define FF_DONTCARE     (0<<4)  /* Don't care or don't know. */
#define FF_ROMAN        (1<<4)  /* Variable stroke width, serifed. */
                                /* Times Roman, Century Schoolbook, etc. */
#define FF_SWISS        (2<<4)  /* Variable stroke width, sans-serifed. */
                                /* Helvetica, Swiss, etc. */
#define FF_MODERN       (3<<4)  /* Constant stroke width, serifed or sans-serifed. */
                                /* Pica, Elite, Courier, etc. */
#define FF_SCRIPT       (4<<4)  /* Cursive, etc. */
#define FF_DECORATIVE   (5<<4)  /* Old English, etc. */

/******************************************************************/
/* our stuff............*/
#define MODULENAME	"deskjet"

/* DeskJet Family prtIndex constants.  HACK:  These MUST correspond to the
 * indexes from DEVNAME_BASE in the resource file.
 */
#define DESKJET_None        0
#define DESKJET_128K        1
#define DESKJET_256K        2
#define DESKJET_PLUS_None   3
#define DESKJET_PLUS_128K   4
#define DESKJET_PLUS_256K   5
#define DESKJET_PLUS_384K   6
#define DESKJET_PLUS_512K   7

/*	Resource file families
 */
#define XFACES     256
#define TRANSTBL   257
#define PAPERFMT   258
#define MYFONT     259
#define PCMFILE    260

/*	Resource constants
 */
#define XTBL_USASCII    1
#define XTBL_ROMAN8     2
#define XTBL_GENERIC7   3
#define XTBL_GENERIC8   4
#define XTBL_ECMA94     5
#define XTBL_MATH8      6

#define PAPER1          1

#define FACES1          1

#define PF_NORMAL       1
#define PF_HACK         2

/* dialogs */
#define DTMODE		1
#define OPTIONS 	2
#define LOTSOF_FONTSDLG 3
#define SFABOUT		4

/*printer capability flags*/
#define HPJET		0x0001	/*printer has capabilities of a 'basic' laserjet */
#define HPPLUS		0x0002	/*printer has capabilities of a laserjet plus    */ /* (Never Used) */
#define HP500		0x0004	/*printer has capabilities of a laserjet 500     */ /* (Never Used) */
#define LOTRAY		0x0008	/*lower tray is handled                          */
#define NOSOFT		0x0010	/*printer doesn't support d.l. fonts             */
#define NOMAN		0x0020	/*manual feed is not supported                   */
#define NOBITSTRIP	0x0040	/*print cannot support internal bit stripping    */
#define MANENVFEED  0x0080  /*printer supports manual envelope feed          */
#define HPEMUL		0x0100	/*printer emulates an hplaserjet                 */ /* (Never Used) */
#define NEWENVFEED  0x0200  /*printer supports new (LJ IID) envelope feed    */
#define HPLJIIP     0x0400  /*Has HP LJ IIP white rules and compression      */


#define PRINTDUPLEX	0x1000	/*printer can print duplex                       */
#define AUTOSELECT	0x2000	/*printer selects paper bin based on paper size  */
#define BOTHORIENT	0x4000	/*printer can print fonts in any orientation     */
#define HPSERIESII  0x8000  /*printer has capabilities of a series II        */

/*
 *  Warning: Remember to check these guys out.  remove this message afterwards
 */

#define HPIIDDUPLEX 0x0000  /*printer can print LJ IID duplex*/
#define ANYENVFEED  0	/* (MANENVFEED | NEWENVFEED) */
#define ANYDUPLEX   0	/* (PRINTDUPLEX | HPIIDDUPLEX) */

/* bits for the options dialog
 *
 *  IF YOU ADD A CAP BIT HERE, ALSO PUT IT IN DEVICE.I
 */
#define OPTIONS_DPTEKCARD   0x0001  /* enable DP-TEK LaserPort */
#define OPTIONS_RESETJOB    0x0002  /* reset printer between jobs */
#define OPTIONS_FORCESOFT   0x0004  /* always do soft fonts */
#define OPTIONS_VERTCLIP    0x0008  /* allow vertical clip */

/* Icon controls for options dialog */

#define OPT_ICON	70

/* other options dialog constants */

#define OPTN_DLG_BASE   100
#define OPTN_IDDPTEK    (OPTN_DLG_BASE+OPTIONS_DPTEKCARD)

/*default caps = HP LaserJet*/
#define JETCAPS (NOBITSTRIP & NOSOFT & HPJET)
#define JETOPTS 	(OPTIONS_DPTEKCARD | OPTIONS_RESETJOB)
#define DEVMODE_MAXCART 8

typedef struct {
    DEVMODE dm;
    short  prtIndex;       				/* index from DEVNAME base in string table            */
    short  cartIndex[DEVMODE_MAXCART];	/* index from CART_BASE in string table for cartridge */
    short  numCartridges;  				/* number of cartridges selected                      */
    short  cartind[DEVMODE_MAXCART]; 	/* index from CART_ESC_BASE to cartridge font         */
    short  cartcount[DEVMODE_MAXCART];  /* number of cartridge fonts                          */
    short  romind;         				/* index from ROM_ESC_BASE to rom fonts               */
    short  romcount;       				/* number of rom fonts                                */
    short  prtResFac;      				/* printer resolution                                 */
    short  prtCaps;        				/* bit field of printer capabilites                   */
    short  paperInd;       				/* index DEVNAME in string table                      */
    short  availmem;       				/* available mem in Kbytes                            */
    short  maxPgSoft;      				/* limit of soft fonts per page                       */
    short  maxSoft;        				/* maximum of soft fonts that can be downloaded       */
    short txwhite;		    			/* white text intensity		                          */
    short options;		   				/* bit field for options dialog	                      */
    short fsvers;		      			/* fontSummary version number	                      */
    } DJDEVMODE;

typedef DJDEVMODE far *LPDJDEVMODE;

/* scalefactors for GDI to go from 300dpi to printer res
 */

#define SF75   2
#define SF150  1
#define SF300  0

/* dialog and device mode constants
 */

#define PRTBOX      10
#define MEMBOX      11
#define CARTBOX     12

#define PORTRAIT    15
#define LANDSCAPE   16
#define IDPORTLAND    17

#define SIZEBOX     29   /*Windows 3.0*/
#define LETTER      20
#define DINA4       21
#define LEGAL       22
#define ENVELOPE    23
#define LASTPAPER   23
#define B5          23
#define EXEC        24
#define A3          25
#define LEDGER      26

#define TRAYBOX     30   /* Windows 3.0 only */
#define DEFTRAY     31
#define LOWTRAY     32
#define MANFEED     33
#define AUTOFEED    34

#define DPI75       34
#define DPI150      35
#define DPI300      36

#define COPYBOX     40
#define NUMCARTS    41
#define DUPLEX      42

#ifdef WINDOWS_30
    #define NODUPLEX    43
    #define VDUPLEX     44
    #define HDUPLEX     45
#endif

#define IDSOFTFONT  50
#define IDOPTION    51   /* Windows 3.0 only */
#define IDABOUT     52   /* Windows 3.0 only */
#define IDHELP      53   /* Windows 3.0 only */

/* soft font dialog constants */

#define SF_FILELIST      100
#define SF_FONTLIST      101
#define SF_ADDBUTTON     102
#define SF_DELETEBUTTON  103
#define SF_OKBUTTON      104
#define SF_CANCELBUTTON  105
#define SF_PERMRADIO     106
#define SF_TEMPRADIO     107
#define SF_FILETOKEN     108
#define SF_FILENMEDIT    109

#ifdef DIALOG_MESSAGES
/* Loading lots of fonts dialog constants */
#define LOTSFONT_PCNT	200
#define LOTSFONT_FONT	201
#endif


/*actual memory values*/

#define JETMEM		65     /*available mem on laserjet*/
#define PLUSMEM		395    /*available mem on a laserjet plus*/
#define OPT2M		1895   /*available mem on a 2M option*/
#define PlusMemStg	"512 KB"

/*default # fonts per page/job*/

#define MAXPGSOFT 16
#define MAXSOFT   32

#define MAX_COPIES	9999
#define MAX_MEM		9999

/*stuff for print dialog*/
#define MAX_PRINTERS 8        /* Max printers for our driver is 2 not 30*/
#define MAX_CARTRIDGES 50
#define MAX_PAPERLIST	 5
#define MAX_PAPERSOURCES 10
#define MAX_PAPERSIZES	 10
#define STR_LEN 100

/*number of cartridges visible in the cartridge list box*/
#define NUMVISIBLE_CARTS 5


