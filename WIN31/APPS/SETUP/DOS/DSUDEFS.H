/****************************************************************************

 DSUDEFS.H - contains global defines used by DOS portion of setup for WIN 3.1

 Paul Kennedy
 Copyright (C) Microsoft, 1990
 October 1990

 Modification History:

 10/19/90 PK -- Massive code cleanup
 10/22/90 MC -- Add OEM_ID to replace 'O' for OEM file marker.

****************************************************************************/

/* These defines are used in the checkfreespace function call. */

#define NEWINST   1
#define UPD3X     2
#define UPD2X     3
#define NETADMIN  4        /* New netadmin setup */
#define NETADMUPD 5        /* updating 3.x netadmin setup */

#define MAXHELPLINES 17

/* some common #define's */

#define TRUE      1
#define FALSE     0
#define INIT      (-1)
#define ZOMBIE    2

//
// defines to do with Gas Gauge
//
#define GG_WIN_LEFT     6
#define GG_WIN_TOP      15
#define GG_WIN_HEIGHT   7        // How Many rows of characters to display
#define GG_WIN_LENGTH   70

#define GG_GAUGE_POS_X  GG_WIN_LEFT+10
#define GG_GAUGE_POS_Y  GG_WIN_TOP+4
#define GG_GAUGE_LENGTH 50       // 50 bars worth 2% each

#define GG_PRCNT_FLD_X  GG_WIN_LEFT+33
#define GG_PRCNT_FLD_Y  GG_WIN_TOP+2

#define TWO_PERCENT_BAR 219   // 0xDB == OK for CP 850
#define ONE_PERCENT_BAR 221   // 0xDD == Not of for CP 850


//
// Other defines
//

#define MIN_MEM         30312    // Min memory in paragraphs.
#define MIN_MOUSE_VER   0x820    // Min acceptable DOS Mouse driver version

#define OEM_ID          0x7E     // Used as logical disk ID for OEM files.

#define SWITCH_CHAR     '/'      // Translatable switch character
#define WINDOWS_310     0x1003   // Windows ver 3.10. (bytes swaped so I can do a word compare.)
#define WINDOWS_300     0x0003   // Windows ver 3.00. (bytes swaped so I can do a word compare.)
#define DEB_VER_30A     0x0041
#define DEB_VER_DEMO    0x005a
#define DEB_VER_RETAIL  0x0001

#define TEXT_25_X_80    0x03     // 25 X 80 text mode for cga ega

#define MAX_CP_LEN      4

#define DELLIST         "DelFiles"       // Files to delete in prep for upgrade
#define RENLIST         "RenFiles"       // Files to rename in prep for upgrade
#define OLDWIN          "win200.bin"     // Name of old winver to look for
#define SYSINF_SHELL    "shell"          // profile string for system.inf
#define SYSINF_DEVICE   "device"         // profile string for system.inf
#define INT13NAME       "*int13"         // Name of INT 13 VxD for FastDisk
#define WDCTRLNAME      "*wdctrl"        // Name of WDCtrl VxD for FastDisk
#define ENABLEWDCTRLNAME "32BitDiskAccess" // Name of Enable BOOL for FastDisk
#define SZON            "ON"
#define SZOFF           "OFF"
#define LANMAN10VXD     "lanman10.386"   // Name of LanMan / MSCDEX CLD bug-fix VxD.
#define DATA            "data"           // name of data section
#define WELCOME         "welcome"        // welcome= section of setup.inf
#define STARTUP         "startup"        // version= section of setup.inf
#define DEFAULTDIR      "defdir"         // defdir = c:\windows
#define DEFLANG         "deflang"        // get default lang from setup.inf
#define NO_CHANGES      "No Changes"     // string for option 0 in menu picks
#define SCREEN_BUFF     4000             // required to save screen
#define DEFXLAT         "data.defxlat"   // default xlat table lookup.
#define LOGODATA2X      "data.2xlogodata"
#define WINSRC          "win.src"
#define WININI          "win.ini"
#define WININICOPY      "winini.w31"
#define SYSTEMINI       "system.ini"
#define SYSTEMINICOPY   "sysini.w31"
#define DRIVERS         "*.drv"
#define FONTS           "*.fon"
#define DLL             "*.dll"
#define GRB             ".grb"
#define LGO             ".lgo"
#define DRV             ".drv"
#define WIN_CNF         "win.cnf"
#define NET             "net"
#define WINVER2         "2.X"
#define WINVER3         "3.00"
#define WIN_UPD_ROOT    "win.upd.root"
#define WIN_UPD_SYS     "win.upd.sys"
#define WIN_UPD_DRIVERS "win.upd.drivers"
#define WIN_UPD_386     "win.upd.386"
#define WINVER          "winver"
#define CFHN            "2"
#define NO              "no"
#define NETSETUP        "NetSetup"
#define MOUSEDRV        "MouseDrv"
#define CODEPAGE_PROF   "codepage"
#define ASPECT_PROF     "aspect"
#define DEFAULT_ASPECT     "100,96,96" /* Default display aspect is VGA. */
#define SETUP_EXEC_SWITCH  "/V:"

/* These strings identify the type of oldapp fonts that will be installed
   into system.ini depending on display type. */

#define CGA_WOA         "cga"
#define EGA_WOA         "ega"
#define HERC_WOA        "herc"

/* Argument used when calling fnEditor and fnChooseOption functions. These
   function arguments tell these functions whether or not to process the
   ESC key. */

#define NO_ESC_OPT      FALSE
#define ESC_OPT         TRUE

/* These strings will be appended to the names of language drivers and
   keyboard dll's when they are displayed as choices in both the initial
   setup and maintain mode. (These will need to be translated). */

#define LANGUAGE_DRIVER " Language Driver"

/* These determine the order in which the description strings for devices
 * will be displayed on the "verify system detection" screen during first
 * time Setup. */

#define FT_MACHINE_POS     0
#define FT_DISP_POS        1
#define FT_MOUSE_POS       2
#define FT_KEYB_POS        3
#define FT_KEYBDLL_POS     4
#define FT_LANG_POS        5
#define FT_NET_POS         6
#define FT_OK              7

/* These determine the order in which the description strings for devices
 * will be displayed on the "verify system detection" screen during
 * maintenance mode Setup. */

#define MM_MACHINE_POS     0
#define MM_DISPLAY_POS     1
#define MM_MOUSE_POS       2
#define MM_KEYB_POS        3
#define MM_KEYBDLL_POS     4
#define MM_LANG_POS        5
#define MM_CP_POS          6
#define MM_NET_POS         7
#define MM_ACCEPT_CONFIG   8

/* Array indices of description strings for first time Setup. */

#define FT_MACHINE_DESC_POS   0
#define FT_DISP_DESC_POS      1
#define FT_MOUSE_DESC_POS     2
#define FT_KEYB_DESC_POS      3
#define FT_KEYBDLL_DESC_POS   4
#define FT_LANG_DESC_POS      5
#define FT_NET_DESC_POS       6
#define FT_OK_DESC_POS        7

#define FT_NUM_DESC_STRS      8

/* Array indices of description strings for maintenance mode Setup. */

#define MM_MACHINE_DESC_POS   0
#define MM_DISP_DESC_POS      1
#define MM_MOUSE_DESC_POS     2
#define MM_KEYB_DESC_POS      3
#define MM_KEYBDLL_DESC_POS   4
#define MM_LANG_DESC_POS      5
#define MM_CP_DESC_POS        6
#define MM_NET_DESC_POS       7
#define MM_OK_DESC_POS        8

#define MM_NUM_DESC_STRS      9


/* These defines are used in calling the fnIniEdit() func. These are */
/* the possible action values. Not mutually exclusive */

#define ADD                1
#define REMOVE             2
#define WRITE              4
#define RETURN             8
#define PROF_LIST          16
#define DISCARD_FIRST      32

/* These defines are used in calling the fnPaintErrorText function. They are
   the three possible modifiers that determine how the error and keyboard
   are managed in the error handling functions. */

#define FATAL              1
#define NON_FATAL          2
#define CUSTOM             4

/* These defines are used as return codes from the fnChangeDevice to indicate
   the status of the function call. */

#define NO_CHANGE          0
#define CONFIG_MODIFIED    2

/* Argument for fnfinished, force function to print exit message or not. */

#define EXIT_NO_MSG        0
#define EXIT_MSG           1

/* Argument for fnChooseAltDevice, tell function whether or not to provide
   an "OEM or other driver" choice. */

#define NO_OEM             0
#define OEM_CHOICE         1

/* These two guys are used as arguments in the fnUpdateSysIniLine() function
   call. They tell the func whether on not to leave the drive spec attached
   to the RHS of the new profile string. See func headers for more info. */

#define  STRIP       TRUE
#define  NO_STRIP    FALSE

/* These bit definitions are returned from fnChooseAltDevice().
   This allows the maintenance mode of Setup to determine which system.ini
   entries to modify.  These are also used to determine which device is
   being changed in the fnChooseAltDevice() call. */

#define NEW_DISP           0x0001
#define NEW_MOUSE          0x0002
#define NEW_KEYB           0x0004
#define NEW_LANG           0x0008
#define NEW_NET            0x0010
#define NEW_DLL            0x0020
#define NEW_CODEPAGE       0x0040
#define NEW_MACHINE        0x0080

#define NEW_SETUP          0x0100

/* All of the above. */
#define NEW_ALL            (NEW_DISP | NEW_MOUSE | NEW_KEYB | NEW_LANG | NEW_NET | NEW_DLL | NEW_MACHINE | NEW_CODEPAGE)

/* These bit definitions are used to handle upgrading. They are set in
   flags field for each SYSINFO structure described in dsutypes.h.
	These flags are always set in fresh install, selectively set in
	upgrade install and maintenance install.                              */

#define UPG_COPYFILE       0x0001       // Copy file from disks set
#define UPG_EDITSYS        0x0002       // Edit entry in system.ini
#define UPG_FRESH          0x0003       // Copy & Edit
#define UPG_NONE           0x0000       // No actions
#define UPG_OEM_DRIVER     0x0004       // OEM or unknown driver
#define UPG_TRANSLATED     0x0008       // name was translated
#define UPG_OEM_PRESERVED  0x0010       // Driver has been preserved

/* These defines are used for network installation section               */

#define NET_DEST_WINDIR    1
#define NET_DEST_SYSDIR    2
#define NET_DEST_UPDATE    3



/* These bit definitions are used in sumain in the getdestpath function. */

#define MKDIROK            0x1
#define FREESPACEOK        0x2

/* Field definitions for information residing in setup.inf */

#define GENERAL_DESCRIPTION_FIELD         2
#define GENERAL_DRIVER_FIELD              1
#define KEYB_DESCRIPTION_FIELD            1
#define VDD_FIELD                         6
#define ASPECT_RATIO_FIELD                3
#define LOGO_CODE_FIELD                   5
#define LOGO_DATA_FIELD                   9
#define DISP_OPT_FIELD                    10
#define MOUSE_VDD_FIELD                   3
#define MOUSE_OPT_FIELD                   4
#define NET_HELP_FIELD                    3
#define NET_VDD_FIELD                     7
#define CP_OEMFONT_FIELD                  2
#define CP_WOAFONT_FIELD                  3
#define CP_DESC_FIELD                     4
#define NET_OPT_FIELD                     4
#define NET_WINSECT_FIELD                 5
#define NET_SYSSECT_FIELD                 6


/* This will be the logical drive spec prepended to any OEM third party
   driver that is choosen during the setup process. There is a need to
   distinguish these files from files supplied on the MS Windows disk
   set because we must copy these files while the user has inserted the
   OEM disk. The OEM files are not copied from the MS disk set. */

#define OEM_SPEC             "O:"
#define INVALID_CHOICE        -1  /* Used to distinguish between a valid
				     and invalid choice returned from
				     fnChooseOption, in fnGetUserSelectedOEM */



/****************************************************************************

 Field numbers for [machine] section of setup.inf

****************************************************************************/

#define     MACH_DESC_FLD     1   //   "MS-DOS or PC-DOS System"
#define     MACH_SYS_FLD      2   //   ,system,
#define     MACH_KBD_FLD      3   //   kbd,
#define     MACH_KEYTYPES_FLD 4   //   t4s0enha,
#define     MACH_MOUSE_FLD    5   //   nomouse,
#define     MACH_DISP_FLD     6   //   egahires,
#define     MACH_SOUND_FLD    7   //   sound,
#define     MACH_COMM_FLD     8   //   comm,
#define     MACH_HIMEM_FLD    9   //   nohimemswitch,
#define     MACH_EBIOS_FLD    10  //   ebios,
#define     MACH_COOKZ_FLD    11  //   cookies

/****************************************************************************

 Field numbers for various [....cookz] section(s) of setup.inf

****************************************************************************/

#define     COOKZ_SYS_FLD     1   // system.ini
#define     COOKZ_SECT_FLD    2   // 386enh
#define     COOKZ_DESC_FLD    3   // "device=foo.386"
#define     COOKZ_FILE_FLD    4   // 6:foo.386


/*
   Defines used for detecting subsytems on PS/2 (microchannel) Mother Board
 */

#define  VIDEO_SUBSYSTEM      0x80

//
// Character used in setup.inf to override display, keyboard or mouse
// which has been detected.
//
#define  DETECT_OVERRIDE_CHAR   '!'
//
// Character used in AI file to override network, machine, display, or
// mouse which may need to be upgraded.
//
#define  UPGRADE_OVERRIDE_CHAR  '!'



/* These flags   are user for SearchTSR in dsutsr.c       */

#define TSR_SEARCH_BAT        0x01
#define TSR_SEARCH_SYS        0x02
#define TSR_SEARCH_MEM        0x04


/* These defines are used in fnWriteConfig() in sumaint.c */

#define WRITE_CONFIG_SYS      0
#define WRITE_CONFIG_WIN      1
#define WRITE_CONFIG_NONE     2

/* Help and Error window screen position definitions */

#define  DWINLENGTH   68   /* This is the width of a help window   */
#define  DTOP         3    /* Starting Y position of a help window */
#define  DLEFT        6    /* Starting X position of a help window */

#define  EWINLENGTH   50   /* This is the width of an error window   */
#define  ETOP          4   /* Starting Y position of an error window */
#define  ELEFT        15   /* Starting X position of an error window */

/* Define EL to be the leftmost starting point for text that will be printed
 * in error windows.
 */
#define  EL           (ELEFT + 2)

#define  LEFTINFOMARG   5
#define  RIGHTINFMARG   74
#define  LEFTHELPMARG   4

#define  LEFTCSHELPMARG 32
#define  CSHELPLINES    12
#define  CSHELPTOP      7

#define  TSRNAMESLINE   14
#define  DISKVERIFYLINE 11

#define  TWINLENGTH     RIGHTINFMARG-LEFTINFOMARG+1 /* Maximum length of a line of text */
#define  MAXERRORSIZE   24-ETOP  /* Maximun error window Y size */
#define  MAXDIALOGSIZE  24-DTOP  /* Maximun help window Y size  */
#define  MAXSCREENSIZE  24       /* Maximum text screen size    */

#define  STATUSX        56
#define  STATUSY        24

#define  MAXHELPSCREENS 10   /* Up to 10 help screens per info screen */
#define  MAXCHOICES     20   /* maximum number of choices allowed. */

#define  MAXCHOICELEN   65   /* max length of a choice string. */

/* These appear in suinst.asm as equates because these are the error */
/* codes that my INT24 handler will return. */

#define  ERR_UNKNOWN         0        /* Unknown error. */
#define  ERR_NOTREADY        1        /* Drive not ready error */
#define  ERR_WRITE              2        /* write error on drive ? */
#define  ERR_GENERAL         3        /* Not a disk error ? */

#define  ERR_FLOPPY_NOTREADY 21       /* Floppy disk not ready. */
#define  NET_ERROR           31       /* Network related error. */

/* These two WDCtrl error codes must match their definitions in wdrminit.asm. */

#define  ERR_WDCTRL_FATAL        41   /* Fatal error during WDCtrl detection
				      ** initialization. */
#define  ERR_WDCTRL_BAD_SOFTWARE 42   /* Somebody called the Int 13h watchdog
				      ** during WDCtrl detection. */

#define  RETRY               1        /* Return code for I24 retry. */
#define  ABORT               3        /* Return code for I24 abort. */

/* constants for video output and keyboard input */
/* PC 16-bit keyboard input characters: */

#define ONE        0x0031      /* 1 key. */
#define TWO        0x0032      /* 2 key. */
#define BS         0x0008      /* backspace */
#define DEL        0x5300      /* PC DEL key */
#define INS        0x5200      /* PC INS key */
#define ENTER      0x000D      /* carriage return */
#define SPACE_BAR  0x0020      /* Spacebar hey */
#define ESC        0x001B      /* Escape key */
#define ESC_KEY    0x1b1b      /* Rscape ker return value. */
#define UP         0x4800      /* PC up arrow */
#define DOWN       0x5000      /* PC down arrow */
#define LEFT       0x4B00      /* PC left arrow */
#define RIGHT      0x4D00      /* PC right arrow */
#define HOME       0x4700      /* PC HOME key */
#define END        0x4F00      /* PC END key */
#define PGUP       0x4900      /* PC page up key */
#define PGDN       0x5100      /* PC page down key */
#define F1         0x3B00      /* PC F1 key Function Key */
#define F3         0x3D00      /* PC F3 key Function Key */


#define  ON         0xFF       /* Used to turn cursor off */
#define  OFF        0x00       /* Used to turn cursor on  */


/****************************************************************************

 Color Definitions

****************************************************************************/

#define COBLACK           0x0
#define COBLUE            0x1
#define COGREEN           0x2
#define CORED             0x4
#define COCYAN            (COBLUE + COGREEN)
#define COMAGENTA         (COBLUE + CORED)
#define COORANGE          (CORED  + COGREEN)
#define COWHITE           (CORED  + COGREEN + COBLUE)
#define COGREY            COBRIGHT(COBLACK)
#define COBRIGHTWHITE     COBRIGHT(COWHITE)
#define COYELLOW          COBRIGHT(COORANGE)

/* valid monochrome colors */

#define   CAWHITEONBLACK                CAMAKE(COWHITE, COBLACK)
#define   CAWHITEONWHITE                CAMAKE(COWHITE, COWHITE)
#define   CABLACKONWHITE                CAMAKE(COBLACK, COWHITE)
#define   CABLACKONBLACK                CAMAKE(COBLACK, COBLACK)
#define   CABRIGHTWHITEONBLACK          CAMAKE(COBRIGHTWHITE, COBLACK)
#define   CABLACKONBRIGHTWHITE          CAMAKE(COBLACK, COBRIGHTWHITE)

/*   -- These are the modes we can use to write to the screen --   */

#define DMNORMAL      0     /* Change text, fcolor, and bcolor (all)     */
#define DMTEXT       0x100  /* Change text but leave fcolor, bcolor      */
#define DMFOREBACK   0x200  /* Change fcolor, bcolor, but not text N.I.  */
#define DMFORE       0x300  /* Change fcolor, but not text  N.I.         */
#define DMBACK       0x400  /* Change bcolor only. N.I.                  */
#define DMTEXTFORE   0x500  /* Change Text & fcolor only.                */
#define DMTEXTBACK   0x600  /* Change text & fcolor, but not bcolor N.I. */
#define DMSPECIALMIN 0x700  /* Change text and bcolor, but not fcolor    */
#define DMTEXTMAPB   0x800  /* Change Text and foreground colot N.I.     */
#define DMTEXTMAPF   0x900  /* Change background color only N.I.         */
#define DMMAPB       0xA00  /* Change foreground color only              */
#define DMMAPF       0xB00  /* Change backgroung & foreground color only */

/* The isa definitions below are indexes into the array of screen attributes
   defined in defcolor.c These definitions simply allow me to associate
   colors to parts of the setup text as opposed to trying to associate
   indexes to setup text. */

#define  ISAMAX                 16     /* The maximum number of isa's */

#define  ISABLUEONCYAN          0
#define  ISABLUEONBLUE          1
#define  ISABLUEONWHITEHL       2
#define  ISABRIGHTWHITEONBLUE   3
#define  ISAWHITEONBLUE         4
#define  ISABLUEONBLUE2         5
#define  ISABLACKONWHITE2       6
#define  ISABLUEONWHITE         7
#define  ISAWHITEONRED          8
#define  ISABLACKONRED          9
#define  ISAWHITEONBLUE2        10
#define  ISAWHITEONWHITE        11
#define  ISABLACKONWHITE        12
#define  ISAREDONWHITE          13
#define  ISAYELLOWONBLUE        14
#define  ISAWHITEONBLACK        15

#define  HILIGHT_ON      (DMMAPF | ISABLUEONWHITEHL)
#define  HILIGHT_OFF     (DMMAPF | ISAWHITEONBLUE)

//#define StdWindowColor  (dmMapF | isaWhiteOnBlue)

/* Finaly, these are the color definitions for all of setup's displays. */

/* These are colors used in srandard displays. */

#define  STDBANNERCOLOR              ISAWHITEONBLUE
#define  STDPARSLEYCOLOR             ISAWHITEONBLUE
#define  STDSCREENTITLECOLOR         ISABRIGHTWHITEONBLUE
#define  STDTEXTCOLOR                ISAWHITEONBLUE
#define  STDFOOTERCOLOR              ISABLACKONWHITE
#define  STDFOOTERTEXTCOLOR          ISABLACKONWHITE

/* These are colors used in Help displays. */

#define  HLPBANNERCOLOR              ISABLUEONWHITE
#define  HLPPARSLEYCOLOR             ISABLUEONWHITE
#define  HLPSCREENTITLECOLOR         ISABLUEONWHITE
#define  HLPTEXTCOLOR                ISABLACKONWHITE2
#define  HLPFOOTERCOLOR              ISABLUEONBLUE2
#define  HLPFOOTERTEXTCOLOR          ISAWHITEONBLUE2

/* These are colors used in error pop-up type displays. */

#define  ERRTEXTCOLOR                ISAREDONWHITE
#define  ERRWINDOWCOLOR              ISAWHITEONWHITE
#define  ERRFOOTERTEXTCOLOR          ISAREDONWHITE

/* These are miscellaneous colors used in dialog parts of standard displays. */

#define  OPTIONTEXTCOLOR             ISAWHITEONBLUE
#define  OPTIONPOINTERCOLOR          ISABLUEONCYAN
#define  DIALOGWINDOWCOLOR           ISACYANONCYAN
#define  HLPWINDOWCOLOR              ISAWHITEONWHITE
#define  STDWINDOWCOLOR              ISAWHITEONBLUE
#define  EDITFIELDCOLOR              ISABLACKONWHITE

#define  GASGAUGECOLOR               ISAYELLOWONBLUE

/*************************************************************************
*
* Error #s for info and error screens
*
**************************************************************************
*/

#define  SERR_001     "S001"         // Open setup.inf failure in dsu_main.c
#define  SERR_002     "S002"         // Load setup.inf failure in dsu_main.c
#define  SERR_003     "S003"         // setup.ini can not be written in dsuuvcd.c
#define  SERR_004     "S004"         // entry not found in setup.inf ( winexec.krnl386)
#define  SERR_005     "S005"         // entry not found in setup.inf ( winexec.krnl286)
#define  SERR_006     "S006"         // entry not found in setup.inf ( winexec.dosx)
#define  SERR_007     "S007"         // entry not found in setup.inf ( special_adapter.cdrom)
#define  SERR_008     "S008"         // entry not found in setup.inf ( winexec.himemexe)
#define  SERR_009     "S009"         // entry not found in setup.inf ( winexec.himemcmd)
#define  SERR_010     "S010"         // entry not found in setup.inf ( welcome)
#define  SERR_011     "S011"         // entry not found in setup.inf ( welcome)
#define  SERR_012     "S012"         // entry not found in setup.inf ( machine line)
#define  SERR_013     "S013"         // entry not found in setup.inf ( machine cookies)
#define  SERR_014     "S014"         // entry not found in setup.inf ( winexec.execstd)
#define  SERR_015     "S015"         // entry not found in setup.inf ( winexec.execcmd)
#define  SERR_016     "S016"         // entry not found in setup.inf ( [user])
#define  SERR_017     "S017"         // entry not found in setup.inf ( [user] empty)
#define  SERR_018     "S018"         // entry not found in setup.inf ( [user] ??)

#define  SERR_019     "S019"         // win.com not created in dsu_main.c
#define  SERR_020     "S020"         // system.ini was not correctly updated in dsu_main.c
#define  SERR_021     "S021"         // system.ini was not correctly updated in dsumaint.c
#define  SERR_022     "S022"         // setup did not save state in system.ini
