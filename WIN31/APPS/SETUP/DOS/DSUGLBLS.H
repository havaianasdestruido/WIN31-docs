/****************************************************************************

 DSUGLBLS.H - contains global vriables used by dos portion of setup for
               WIN 3.1

 PK
 Copyright (C) Microsoft, 1990
 October 1990

 Modification History:

 10/19/90 PK -- Massive code cleanup

****************************************************************************/

/*  Hardware Identification structure, Initialized */

#include "dsudnet.h"		    // get net detection fn's defined

IDTYPE ID =
{
   DEFAULT_MACHINE,  //  Machine
   VGA,              //  Display
   PCAT_ENHANCED,    //  Keybrd
   MSPS2_MOUSE,      //  Mouse
   UNKNOWN_NET,      //  Net
   0,                //  Net Version
   1,                //  Country
   HD_OTHER          //  Hard Disk
};

BOOL gbIsNetAdministrator = FALSE; // becomes TRUE if "setup -a"
BOOL gbWeAreBeingExeced   = FALSE; // becomes TRUE if "setup -!"
BOOL gbIsMaint            = FALSE; // becomes true if maintain mode entered
BOOL gbRunDiagnosisTests  = TRUE;
BOOL gbStartWin           = TRUE;  // will become false if cannot start win
BOOL gbIs386              = TRUE;  // Win386 installation?
BOOL gbIsUpgrade          = FALSE; // will become true if upgrade type inst
BOOL gbIsOEMInf           = FALSE; // becomes true is we have opened an OEM
                                   //   .inf file.
BOOL gbUseMonoAttr        = FALSE; // Force setup to use mono display attribs.
BOOL gbNoMSDOSDetect      = FALSE; // If true, do not try to detect MS-DOS.
BOOL gbDoMouseDrv         = TRUE;  // Controller for DOS mouse driver install.
BOOL gbWin3to31           = FALSE; // Windows 3.00 to 3.1 upgrade flag.
BOOL gbWinCurrentVerUpdate= FALSE; // Windows 3.1 to 3.1 upgrade flag.
BOOL gbTSRSearchFiles	  = TRUE;  // Make a full search for bad TSRs ?
BOOL gbWaitForDiskChange  = FALSE; // FAIL INT 24 DRVNOTRDY until disk change
BOOL gbNotUseEsc          = FALSE; // INT24 Handler don't use ESC option
BOOL gbDiffLang 	  = FALSE; // upgrading over different language

#ifdef DEBUG
BOOL gbIgnoreZombie       = FALSE; // becomes TRUE if "setup -z"
#endif

unsigned guUpgradeFlags   = 0;     // Global upgrade flags

/***************************************************************************

 Global var used to tell my Int24h handler that I'm doing a path search
 and if an int24h is generated to simple abort. This is needed in the case
 someone has a floppy drive on their path.

***************************************************************************/

BOOL gbPathSearch;


/***************************************************************************

 Various global Strings

***************************************************************************/

unsigned guOldWinVersion;         /* Version of Windows we install over */

char gszSetupExe[MAXPATHLEN];

char szInfFile[MAXPATHLEN] = { "setup.inf" };

char *npScreenBuff;               /* Will always point to screen buffer */

char szSetupPath[MAXPATHLEN] = { 0 };
char szDiskPath[MAXPATHLEN] = { 0 };

PINF gPinf;

char *gszWinCom  = "win.com";
char *gszTempWinCom = "w8d4op2t.a4g";
char *gszBootLog = "bootlog.txt";
char *gszWinVer  = "winver.exe";
char *gszWinVerNotExe  = "winver";

TEXTLINE (far *gCurrentCSHelp)[MAXHELPLINES]
                         = NULL;  /* Pointer to current case-sensitive  */
                                  /* help text array if NULL - is absent*/

BYTE gInstallMode = FULL;         /* Type of setup process          */

char *gszDeadOutFile   = "c:\\remove.txt";
char *gszDangerOutFile = "c:\\problems.txt";

long glPassedOptions;             /* Flags we are p[assing to Win part   */

char     gszTranslationSection[MAX_SECT_NAME_LEN] = {'\0'};
char     gszOldWinDiskName[64] ; /* name of Win 3.0 disks - used for    */
unsigned guOldWinDiskNameLen = 0 ;/* translating OEM references          */

/***************************************************************************

 Globaly used string pointers to non-translatable text.
 These are essentially constants.  #define's were not used as they require
 memory every time they are used

***************************************************************************/

char  *GPSZSPECIAL_ADAPT_SECT   =   "special_adapter";
char  *GPSZSYS                  =   "0:system";
char  *GPSZROOT                 =   "0:";
char  *GPSZSYSINI               =   "SYSTEM.INI";
char  *GPSZWININI               =   "WIN.INI";
char  *GPSZHPMOUSE              =   "hpmouse";
char  *GPSZMOUSEHP              =   "mousehp";
char  *GPSZMSMOUSE              =   "mouse";
char  *GPSZTRUE                 =   "TRUE";
char  *GPSZFALSE                =   "FALSE";
char  *GPSZATMPROF              =   "atm.system.drv";
char  *GPSZATMFILE              =   "atmsys.drv";
char  *GPSZFLPROF               =   "display.org";
char  *GPSZFLFILE               =   "shellscr.drv";
char  *GPSZWINDISKNAME          =   "WinDiskName";

char  *GPSZKEYB_SECT_INI        =   "keyboard";
char  *GPSZBOOT_DESC_INI        =   "boot.description";
char  *GPSZKEYTYPE_SECT         =   "keyboard.types";
char  *GPSZKEYBOARD_TABLES_SECT =   "keyboard.tables";
char  *GPSZSYSTEM_SECT          =   "system";
char  *GPSZDISPLAY_SECT         =   "display";
char  *GPSZUSER_FONTS_SECT      =   "fonts";
char  *GPSZCODEPAGE_SECT        =   "codepages";
char  *GPSZSYSTEM_SECT_INI      =   "386enh";
          
/***************************************************************************

 386 Winoldap font profile strings.

***************************************************************************/

char *WOA_Prof_Strings[] = {
"CGA40WOA.FON",
"CGA80WOA.FON",
"EGA40WOA.FON",
"EGA80WOA.FON",
"HERCWOA.FON",
NULL };

/***************************************************************************

 Declare and initialize the GlobalInfo structure. You will probably
 have no clue whats going on here but if you read the comments with the
 structure declaration in dsutypes.h you'll understand.

***************************************************************************/

SYSINFTYPE GI =
{
   {  /* Display */
      0,
	   ES, "display.drv", UPG_FRESH, ES, "display.drv",
	   ES, "display", UPG_FRESH,
	   ES, "286grabber", UPG_FRESH,
	   ES, "386grabber", UPG_FRESH,
	   ES, "fixedfon.fon", UPG_FRESH,
	   ES, "oemfonts.fon", UPG_FRESH,
	   ES, "fonts.fon", UPG_FRESH,
	   ES, "woafont", UPG_FRESH, ES, "woafont.fon",
	   ES, "oemansi.bin", UPG_FRESH,
	   ES,
      0,
	   ES,
      ES,
      ES,
      ES,
      ES,
      ES,
      ES,
	   UPG_FRESH
   },
   {  /* Keyboard */
      0,
	   ES, "keyboard.dll", UPG_FRESH, ES, "keyboard.dll",
	   ES,
      "type",
      "subtype",
      ES,
      "keyboard.typ",
	   UPG_FRESH
   },
   {  /* Mouse */
      0,
	   ES, "mouse.drv", UPG_FRESH, ES, "mouse.drv",
	   ES, "mouse", UPG_FRESH,
	   ES,
	   UPG_FRESH
   },
   {  /* Network */
      ES,			/* version section */
      0,			/* ohandle */
	   ES, "network.drv", UPG_FRESH, ES, "network.drv",	/* driver */
	   ES, "network", UPG_FRESH,				/* vxd */
      ES,			/* wininisect */
      ES,			/* sysinisect */
      UPG_FRESH 		/* update flags */
   },
   {  /* System */
      0,
	   ES, "system.drv", UPG_FRESH, ES, "system.drv",
	   ES, "keyboard.drv", UPG_FRESH,
	   ES, "comm.drv", UPG_FRESH,
	   ES, "sound.drv", UPG_FRESH,
	   ES, "ebios", UPG_FRESH,
	   ES,
      ES,
	   UPG_FRESH
   },
   {  /* Language */
      0,
      ES, "language.dll", UPG_FRESH, ES, "language.dll", "enu",
      UPG_FRESH
   }
};


/***************************************************************************

 Lookup table definition for translating a display type returned from
 detect display function to a profile string tag

***************************************************************************/

// allocate a full size string for this because we may replace it with a
// custom machine name...
char szInvalidMachine[MAX_INF_LINE_LEN] = "invalid";

char *szMachineType[] = {  //   #define               #

szInvalidMachine ,	   //	UNKNOWN_MACHINE       0
"ibm_compatible" ,         //   IBMPC_OR_COMPATIBLE   1
"ast_386_486"    ,         //   AST_386_486           2
"at_and_t"       ,         //   ATT_PC                3
"everex_386_25"  ,         //   EVEREX_386_25         4
"hewlett_packard",         //   HP_PC                 5
"ibm_ps2_70p"    ,         //   IBMPS2_70P            6
"ibm_ps2_l40sx"  ,         //   IBMPS2_L40SX          7
"ncr_386sx"      ,         //   NCR_386_SX            8
"nec_pm_sx+"     ,         //   NEC_PM_SX_PLUS        9
"nec_prospeed"   ,         //   NEC_PROSPEED          10
"toshiba_1200xe" ,         //   TOSHIBA_1200XE        11
"toshiba_1600"   ,         //   TOSHIBA_1600          12
"toshiba_5200"   ,         //   TOSHIBA_5200          13
"zenith_386"     ,         //   ZENITH_386            14
"att_nsx_20"	  ,         //   ATT_NSX_20_SAFARI     15
"apm"            ,         //   APM
"apm_sl"         ,         //   APM_SL


NULL		 };	   //	terminate list

// We need this one as special for preventing first time setup
#define ATT_NSX_20_SAFARI  15


/***************************************************************************

 Lookup table definition for translating a display type returned from
 detect display function to a profile string tag

***************************************************************************/

char* DisplayType[] = {
/*                   #define       index  */
"invalid",        /* UNKNOWN_DISPLAY   0  */
"plasma",         /* COMPAQ_PLASMA     1  */
"olibw",          /* ATT_VDC400_MONO   2  */
"plasma",         /* IBMCGA            3  Not supported except logo like plasma */
"plasma",         /* HPMULTIMODE       4  Not supported except logo like plasma */
"vga",            /* VGA               5  */
"8514",           /* GAD_8514          6  */
"vga",            /* CTVGA             7  */
"hercules",       /* HERC_HIRES_MONO   8  */
"egahires",       /* EGA_128K          9  */
"egahires",       /* EGA_192K          10 */
"egahires",       /* EGA_256K          11 */
"v7vga",          /* VIDEO7VGA         12 */
"vgamono",        /* VGA_MONO          13 */
"vga",            /* COMPAQ_AGB        14 */
"tiga1",          /* TIGA_CD           15 */
"xga16",          /* IBM_XGA           16 */
"vga",            /* COMPAQ_AVGA       17 */

/*    WIN286_ONLY = 16;  Display types above this are 286 only. */

"egahibw",        /* EGA_64K           18 */
"mcga",           /* MCGA              19 */
"egamono",        /* EGAHIRES_MONO     20 */
NULL };


/***************************************************************************

 Lookup table definition for translating a mouse type returned from
 detect mouse function to a profile string tag

***************************************************************************/

char* MouseType[] = {
/*                      #define        index */
"invalid",           /* UNKNOWN_MOUSE     0  */
"nomouse",           /* NO_MOUSE          1  */
"ps2mouse",          /* MSPS2_MOUSE       2  */
"lmouse",            /* LT_MOUSE          3  */
"hpmouse",
NULL };


/***************************************************************************

 Lookup table definition for translating a network type returned from
 the detect net function to a profile string tag

***************************************************************************/

char* NetType[] = {
"nonet",
#ifdef WINBALL
"winball",
#endif
"pathworks",
"3open",
"3share",
"lantastic",
"banyan",
"dlr",
"pclp",
"lanman",
"msnet",
"novell",
"10net",
NULL };

PFNNETDETECT NetDetect[] = {
    NULL,
#ifdef WINBALL
    DetectMS_Winball,
#endif
    DetectDEC_Pathworks,
    Detect3Com_3_Open,
    Detect3Com_3_Share,
    DetectLANtastic,
    DetectBanyan,
    DetectDOS_LAN_Requestor,
    DetectPC_LAN_Program,
    DetectLanMan,
    DetectMS_Network,
    DetectNovell_Netware,
    DetectTCS_10Net,
    NULL };

/***************************************************************************

 Lookup table definition for translating a keyboard type returned from
 the detect keyboard function to a profile string tag

***************************************************************************/

char* KeyboardType[] = {
/*  profile string       #define      index */
"invalid",           /* UNKNOWN_KEYB      0 */
"t1s0oliv",          /* OLI_83KEY         1 */
"t2s1oliv",          /* OLI_102KEY        2 */
"t3s10oliv",         /* OLI_86KEY         3 */
"t4s40oliv",         /* OLI_A101_102KEY   4 */
"t1s42oliv",         /* XT_83KEY          5 */
"t1s4at&t",          /* ATT_302           6 */
"t4s0enha",          /* PCAT_ENHANCED     7 */
"t3s0alat",          /* PCAT_86KEY        8 */
"t1s0pcxt",          /* PCXT_84KEY        9 */
"t3s0hp1",           /* HP_DIN           10 */
NULL };

/***************************************************************************

 Color Stuff

***************************************************************************/

SA rgsa[ISAMAX]=
   {
   /* list : b&w color attribute, color color attribute */

   /*  0, Mono = BlackOnWhite       Color = BlueOnCyan */
         { CABLACKONWHITE,       CAMAKE(COBLUE, COCYAN) },

   /*  1, Mono = WhiteOnBlack       Color = WhiteOnBlack*/
         { CAWHITEONBLACK,       CAMAKE(COWHITE, COBLACK) },

   /*  2, Mono = BlackOnWhite       Color = BlueOnWhite */
         { CABLACKONWHITE,       CAMAKE(COBLUE, COWHITE) },

   /*  3, Mono = BrightWhiteOnBlack Color = BrightWhiteOnBlue */
         { CABRIGHTWHITEONBLACK, CAMAKE(COBRIGHTWHITE, COBLUE) },

   /*  4, Mono = WhiteOnBlack       Color = WhiteOnBlue */
         { CAWHITEONBLACK,       CAMAKE(COWHITE, COBLUE) },

   /*  5, Mono = WhiteOnWhite       Color = BlueOnBlue2 */
         { CABLACKONWHITE,       CAMAKE(COBLUE, COBLUE) },

   /*  6, Mono = BlackOnWhite       Color = BlackOnWhite */
         { CAWHITEONBLACK,       CAMAKE(COBLACK, COWHITE) },

   /*  7, Mono = BlackOnWhite       Color = BlueOnWhite */
         { CABRIGHTWHITEONBLACK,  CAMAKE(COBLUE, COWHITE) },

   /*  8, Mono = BlackOnWhite       Color = WhiteOnRed */
         { CAWHITEONBLACK,       CAMAKE(COWHITE, CORED) },

   /*  9, Mono = BlackOnWhite       Color = BlackOnRed */
         { CAWHITEONBLACK,       CAMAKE(COBLACK, CORED) },

   /* 10, Mono = WhiteOnBlack       Color = WhiteOnBlue2 */
         { CABLACKONWHITE,       CAMAKE(COWHITE, COBLUE) },

   /* 11, Mono = WhiteOnWhite       Color = WhiteOnWhite */
         { CAWHITEONWHITE,       CAMAKE(COWHITE, COWHITE) },

   /* 12, Mono = BlackOnWhite       Color = BlackOnWhite */
         { CABLACKONWHITE,       CAMAKE(COBLACK, COWHITE) },

   /* 13, Mono = WhiteOnBlack       Color = RedOnWhite */
         { CAWHITEONBLACK,       CAMAKE(CORED, COWHITE) },

   /* 14, Mono = WhiteOnBlack       Color = YellowOnBlue */
         { CAWHITEONBLACK,       CAMAKE(COYELLOW, COBLUE) },

   /* 15, Mono = WhiteOnBlack       Color = WhiteOnBlack */
         { CAWHITEONBLACK,       CAMAKE(COWHITE, COBLACK) },
};

/* define two color groups, one for help screens, one for standard text
   screens. */

COLORGROUP StdColors = {
   STDBANNERCOLOR,       /* "Windows Setup" text color */
   STDPARSLEYCOLOR,      /* Color of line of characters below the banner */
   STDSCREENTITLECOLOR,  /* Color of screen title. */
   STDTEXTCOLOR,         /* Color of the rest of the standard screen text */
   STDFOOTERCOLOR,       /* Color of the standard footer bar. */
   STDFOOTERTEXTCOLOR    /* Color of text in the footer. */
};

COLORGROUP HelpColors = {
   HLPBANNERCOLOR,       /* "Setup Help" text color */
   HLPPARSLEYCOLOR,      /* Color of line of characters below the banner */
   HLPSCREENTITLECOLOR,  /* Color of screen title. */
   HLPTEXTCOLOR,         /* Color of the rest of the standard screen text */
   HLPFOOTERCOLOR,       /* Color of the standard footer bar. */
   HLPFOOTERTEXTCOLOR    /* Color of text in the footer. */
};

COLORGROUP BrightColors = {
   STDBANNERCOLOR,       /* "Windows Setup" text color */
   STDPARSLEYCOLOR,      /* Color of line of characters below the banner */
   STDSCREENTITLECOLOR,  /* Color of screen title. */
   STDSCREENTITLECOLOR,  /* Color of the rest of the standard screen text */
   STDFOOTERCOLOR,       /* Color of the standard footer bar. */
   STDFOOTERTEXTCOLOR    /* Color of text in the footer. */
};
