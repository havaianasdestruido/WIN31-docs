/***************************************************************************

INCLUDE FILE: wsuAPPS.h - Application Setup definitions

   This file contains definitions (#define, #typedef, external variable and
   function declarations) used in Windows Setup for setting up applications.
   This file used to be called "pifstuff.h".

   This include files is used in: wsuAPPS.c  (Entry point)
                                  wsuSRCHA.c (App search)
                                  wsuSLCTA.c (Select Apps)
                                  wsuPIF.c   (Create PIFs for DOS apps)

   *********  IMPORTANT  **********

   This file contains typedefs and bit masks which were copied from the pif 
   editor include files.  Do not change before consulting with pif editor 
   sources.
  
   Copyright (C) Microsoft, 1991

HISTORY:

   Modified by:      Date:       Comment:

   PAK               8/21/91     Created

***************************************************************************/

/* Field number indices, used for parsing APPS.INF */

#define PF_PROFSTR         0
#define PF_EXEFILE         0
#define PF_PIFFILE         1  
#define PF_NAME            2
#define PF_DEFPATH         3   
#define PF_CLOSE_ON_EXIT   4 
#define PF_ICONFILE        5   
#define PF_ICONNUM         6  
#define PF_286SECT         7 
#define PF_386SECT         8 
#define PF_CONFLICT        9   
#define PF_OPTIMIZE        10

/* lengths of certain PIF entries */

#define PIFNAMESIZE        30
#define PIFSTARTLOCSIZE    63
#define PIFDEFPATHSIZE     64
#define PIFPARAMSSIZE      64
#define PIFSHPROGSIZE      64
#define PIFSHDATASIZE      64
#define PIFEXTSIGSIZE      16

/* Miscellaneous defines */

#define MAX_INF_SWITCH_LEN 6
#define INVALID_OPTION     0
#define LASTHEADERPTR      0xFFFF
#define STDHDRSIG          "MICROSOFT PIFEX"
#define W386HDRSIG         "WINDOWS 386 3.0"
#define W286HDRSIG30       "WINDOWS 286 3.0"
#define DFLT_ICON_FILE     "PROGMAN.EXE"
#define DFLT_STD_SECT      "std_dflt"
#define DFLT_ENHA_SECT     "enha_dflt"

/* String switches used in APPS.INF to set PIF options */

#define GRAF_MULTXT        "gra"
#define COM1               "c1"
#define COM2               "c2"
#define COM3               "c3"
#define COM4               "c4"
#define NO_SCRN_EXCHANGE   "nse"
#define KEYB               "kbd"
#define PREVENT_PROG_SW    "pps"
#define FULL_SCREEN        "fs"
#define WINDOWED           "win"
#define BACKGROUND         "bgd"
#define EXCLUSIVE          "exc"
#define DETECT_IDLE_TIME   "dit"
#define EMS_LOCKED         "eml"
#define XMS_LOCKED         "xml"
#define USE_HIMEM_AREA     "hma"
#define LOCK_APP_MEM       "lam"
#define LO_RES_GRAPH       "lgr"
#define HI_RES_GRAPH       "hgr"
#define EMULATE_TEXT_MODE  "emt"
#define RETAIN_VIDEO_MEM   "rvm"
#define ALLOW_FAST_PASTE   "afp"
#define ALLOW_CLOSE_ACTIVE "cwa"
#define ALT_SPACE          "asp"
#define ALT_ENTER          "aen"
#define NO_SAVE_SCREEN     "nss"
#define TEXT               "txt"
#define CLOSE_ON_EXIT      "cwe"
#define ALT_TAB            "ata"
#define ALT_ESC            "aes"
#define CTRL_ESC           "ces"
#define PRSCRN             "psc"
#define ALT_PRSCRN         "aps"

/* Standard and Enhanced section options */

#define UNKNOWN_OPTION     -1
#define PARAMS             1 
#define MINCONVMEM         2
#define VIDEOMODE          3 
#define XMSMEM             4 
#define CHECKBOXES         5 
#define EMSMEM             6 
#define CONVMEM            7 
#define DISPLAY_USAGE      8 
#define EXEC_FLAGS         9
#define MULTASK_OPT        10
#define PROC_MEM_FLAGS     11
#define DISP_OPT_VIDEO     12
#define DISP_OPT_PORTS     13
#define DISP_OPT_FLAGS     14
#define OTHER_OPTIONS      15

/* Bit masks for MSFlags field of PIFNEWSTRUCT */

#define GRAPHMASK       0x02
#define TEXTMASK        0xfd
#define PSMASK          0x04
#define SGMASK          0x08
#define EXITMASK        0x10
#define COM2MASK        0x40
#define COM1MASK        0x80

/* Bit masks for behavior field of PIFNEWSTRUCT */

#define KEYMASK         0x10

/* Bit masks for PfW286Flags field of PIF286EXT30 */

#define fALTTABdis286   0x0001
#define fALTESCdis286   0x0002
#define fALTPRTSCdis286 0x0004
#define fPRTSCdis286    0x0008
#define fCTRLESCdis286  0x0010
#define fNoSaveVid286   0x0020
#define fCOM3_286       0x4000
#define fCOM4_286       0x8000

/* Bit masks for PfW386Flags field of PIF386EXT */

#define fEnableClose    0x00000001L
#define fBackground     0x00000002L
#define fExclusive      0x00000004L
#define fFullScreen     0x00000008L
#define fALTTABdis      0x00000020L
#define fALTESCdis      0x00000040L
#define fALTSPACEdis    0x00000080L
#define fALTENTERdis    0x00000100L
#define fALTPRTSCdis    0x00000200L
#define fPRTSCdis       0x00000400L
#define fCTRLESCdis     0x00000800L
#define fPollingDetect  0x00001000L
#define fNoHMA          0x00002000L
#define fHasHotKey      0x00004000L
#define fEMSLocked      0x00008000L
#define fXMSLocked      0x00010000L
#define fINT16Paste     0x00020000L
#define fVMLocked       0x00040000L

/* Bit masks for PfW386Flags2 field of PIF386EXT */

#define fVidTxtEmulate  0x00000001L
#define fVidNoTrpTxt    0x00000002L
#define fVidNoTrpLRGrfx 0x00000004L
#define fVidNoTrpHRGrfx 0x00000008L
#define fVidTextMd      0x00000010L
#define fVidLowRsGrfxMd 0x00000020L
#define fVidHghRsGrfxMd 0x00000040L
#define fVidRetainAllo  0x00000080L

/* AddItemsToGroup() return CODES. */

#define AITG_SUCCESS          0
#define AITG_GROUP_FAILURE    1
#define AITG_ITEM_FAILURE     2

/* PIF Extension Header */
typedef struct {
    char extsig[PIFEXTSIGSIZE];
    unsigned extnxthdrfloff;
    unsigned extfileoffset;
    unsigned extsizebytes;
    } PIFEXTHEADER, *PPIFEXTHEADER, FAR *FPPIFEXTHEADER;

/* PIF Structure */
typedef struct {
    char          unknown;
    char          id;
    char          name[PIFNAMESIZE];
    unsigned      maxmem;
    unsigned      minmem;
    char          startfile[PIFSTARTLOCSIZE];
    char          MSflags;
    char          reserved;
    char          defpath[PIFDEFPATHSIZE];
    char          params[PIFPARAMSSIZE];
    char          screen;
    char          cPages;
    unsigned char lowVector;
    unsigned char highVector;
    char          rows;
    char          cols;
    char          rowoff;
    char          coloff;
    unsigned      sysmem;
    char          shprog[PIFSHPROGSIZE];
    char          shdata[PIFSHDATASIZE];
    unsigned char behavior;
    unsigned char sysflags;
    PIFEXTHEADER  stdpifext;
    } PIFNEWSTRUCT, *PPIFNEWSTRUCT, FAR *FPPIFNEWSTRUCT;

/* WINDOWS/286 3.0 PIF Extension */
typedef struct {
    unsigned      PfMaxXmsK;
    unsigned      PfMinXmsK;
    unsigned      PfW286Flags;
    } PIF286EXT30, *PPIF286EXT30, FAR *FPPIF286EXT30;  

/* WINDOWS/386 3.0 PIF Extension */
typedef struct {
    unsigned      maxmem;
    unsigned      minmem;
    unsigned      PfFPriority;
    unsigned      PfBPriority;
    unsigned      PfMaxEMMK;
    unsigned      PfMinEMMK;
    unsigned      PfMaxXmsK;
    unsigned      PfMinXmsK;
    unsigned      long PfW386Flags;
    unsigned      long PfW386Flags2;
    unsigned      PfHotKeyScan;
    unsigned      PfHotKeyShVal;
    unsigned      PfHotKeyShMsk;
    unsigned char PfHotKeyVal;
    unsigned char PfHotKeyPad[9];
    char          params[PIFPARAMSSIZE];
    } PIF386EXT, *PPIF386EXT, FAR *FPPIF386EXT;

/* Application Structure */
typedef struct tagAPP {
   struct tagAPP * pNext;
   BOOL bUsed;
   BOOL bDupDlg;
   PINF pinf;
   char szName[MAXDESCRIPTION+1];
   char szExe[PIFSTARTLOCSIZE];
   char szPIF[MAX_FILE_SPEC];
} APP, *PAPP;

/* PIF Record */
typedef struct {
   char *pszName;
   PINF  pInf;
} PIFREC, *PPIFREC;

/* Disk Structure */
typedef struct tagDisk {
   struct tagDisk *pNext;
   char           szDesc[MAX_DRIVE_DESC];
   BOOL           bLocal;
   BOOL           bSearch;
} DSDISK, *PDSDISK;

/* PATH Structure */
typedef struct tagPath{
   struct tagPath *pNext;
   char           szDir[MAXPATHLEN+1];  /* For NULL */
   BOOL           bSearch;
} DSPATH, *PDSPATH;

extern PAPP      pAppsFound;
extern char     *gszExeType[];
extern int       giExeNum[];
extern PAPP      pAppsFound;
extern PAPP      pPrevApp;
extern PPIFREC   gpprTable[];
extern HANDLE    hAllPIF;
extern void FAR *fpAllPIF;

/* Exported Dialog Procedures */
BOOL EXPORT wsAppsOptionDlg(HWND, WORD, WORD, DWORD);
BOOL EXPORT wsSpecAppDlg(HWND, WORD, WORD, DWORD);
BOOL EXPORT wsDuplicatePifDlg(HWND, WORD, WORD, DWORD);
BOOL EXPORT wsAppSearchDlg(HWND, WORD, WORD, DWORD);
BOOL EXPORT wsAppConflictDlg(HWND, WORD, WORD, DWORD);
BOOL EXPORT wsSelectAppsDlg(HWND, WORD, WORD, DWORD);
BOOL EXPORT wsAppOptimizeDlg(HWND, WORD, WORD, DWORD);

/* Procedures public to Setup Applications modules */
BOOL PUBLIC SpecifySearchPattern(HWND, PDSDISK*, PDSPATH*, BOOL*, BOOL);
void PUBLIC SearchForApps(HWND, PDSDISK, PDSPATH, BOOL);
BOOL PUBLIC IsWinApp(PSTR);
BOOL PUBLIC OnDontFindList(char *);
BOOL PUBLIC FoundApp(HWND, PSTR, PINF);
BOOL PUBLIC InAppsInf(char *, PINF *, int);
WORD PUBLIC AddItemsToGroup(HWND, int);
int  PUBLIC AddDosAppItem(HWND, PAPP, BOOL);
int  PUBLIC RetryAddDosAppItem(PAPP);
BOOL PUBLIC InitializePIFstructs(void);
void PUBLIC CreateBasePifs(void);



