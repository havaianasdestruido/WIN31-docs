#include <windows.h>
#include <lzexpand.h>
#include "..\lstrfns.h"
#include "cprc.h"
#include "cphelp.h"

// Macros
//////////

// Constants
/////////////

#define CP_ACCEL	100
#define CP_MENU		200

#define MAX_PRINTERS 16

#define PRIVATEINIFILE 1
#define COMPRESSIONFILES 1

#define WINDOWGRID  0

#define INITS    0
#define CLASS   16
#define WIN_INI 20
#define ERRORS  32
#define CHILDREN   48
#define UTILS      64
#define COLOR      72
#define MYFONT    110
#define KBD       140
#define PRN       148
#define DATE      170
#define CONFLICT  186
#define INSTALLIT 196
#define DESKTOP   206
#define STR386    228
#define REMOVEMSG_COLOR  236
#define REMOVEMSG_PRN    237
#define REMOVEMSG_FONT   238
#define REMOVEMSG_PATTERN 239
#define MYPORT    244
#define DAYSOFWK  260
#define MON_OF_YR 276
#define MOUSE     MON_OF_YR+48
#define INSTALL   MOUSE+16
#define NETWORK   INSTALL+16
#define INFO	  600
#define INTL      800  /* Int'l string must remain last to prevent problems
                       when new countries are added */

#define IDS_NETERROR	NETWORK + 1
#define NET_NOTSUPP	NETWORK + 2
#define NET_ERROR	NETWORK + 3
#define NET_MORE	NETWORK + 4
#define NET_POINTER	NETWORK + 5
#define NET_VALUE	NETWORK + 6
#define NET_PASSWORD	NETWORK + 7
#define NET_ACCESS	NETWORK + 8
#define NET_BUSY	NETWORK + 9
#define NET_WINDOWSERR	NETWORK + 10
#define NET_BADUSER	NETWORK + 11
#define NET_OUTOFMEM    NETWORK + 12
#define NET_BADCANCEL	NETWORK + 13

#define NET_JOBID	IDS_NETERROR+0x40
#define NET_JNF 	IDS_NETERROR+0x41
#define NET_JNH 	IDS_NETERROR+0x42
#define NET_BADQ	IDS_NETERROR+0x43
#define NET_BFH 	IDS_NETERROR+0x44
#define NET_COPIES	IDS_NETERROR+0x45

#define WNNC_CON_All (WNNC_CON_AddConnection | WNNC_CON_CancelConnection | WNNC_CON_GetConnections)


#define MEASUREMENTSYS       KBD + 4
#define MEASUREMENTSYSTEMS   2

/* color resources */
#define ALLELEMENTS         -1
#define BACKGROUND           0
#define MDIWINDOW            1
#define CLIENT               2
#define CLIENTTEXT           3
#define MENUBAR              4
#define MENUTEXT             5
#define MYCAPTION            6
#define CAPTION2             7
#define CAPTIONTEXT          8
#define BORDER               9
#define BORDER2             10
#define WINDOWFRAME         11
#define SCROLLBARS          12
#define BUTTONFACE          13
#define BUTTONSHADOW        14
#define BUTTONTEXT          15
#define GRAYTEXT            16
#define HIGHLIGHT           17
#define HIGHLIGHTTEXT       18
#define CAPTION2TEXT        19
#define BUTTONHIGHLIGHT     20
#define ACTIVESTRING        21
#define INACTIVESTRING      22
#define MENUTEXTSTRING      23
#define WINDOWTEXTSTRING    24
#define GRAYTEXTSTRING      25
#define HIGHLIGHTTEXTSTRING 26
#define COLORSCHEMES        27
#define SCHEMEERR           (COLORSCHEMES+4)

#define EASY_ADD  0x01
#define FORCE_ADD 0x02

#define CONFIG_CANCEL -3
#define CONFIG_REMOVE -2

#define  NOSELECT -1	    /* indices for int Selected; */
#define  HOUR	  0	    /* index into rDateTime, wDateTime, wRange */
#define  MINUTE   1
#define  SECOND   2
#define  MONTH	  3
#define  DAY	  4
#define  YEAR	  5
#define  WEEKDAY  6
#if 0
#define  UPTIME   6
#define  DOWNTIME 7
#define  UPDATE   8
#define  DOWNDATE 9
#endif

#define LDF_HOUR    (HOUR << 4)
#define LDF_MINUTE  (MINUTE << 4)
#define LDF_SECOND  (SECOND << 4)
#define LDF_MONTH   (MONTH << 4)
#define LDF_DAY     (DAY << 4)
#define LDF_YEAR    (YEAR << 4)
#define LDF_SEP     ((YEAR+1) << 4)

#define MAX_LDF_SEP 6

typedef struct tagLDF {
  WORD Leadin;
  char LeadinSep[MAX_LDF_SEP];
  WORD Order[3];
  char Sep[2][MAX_LDF_SEP];
  } LDF;

typedef LDF FAR *LPLDF;
typedef LDF NEAR *PLDF;

typedef char _based(_segname("_STACK")) *SPSTR;

#define CONTROLICON 21
#define NINEPINICON 23

#define FIRSTCHILDICON 24
#define COLORICON      24
#define PRNICON        25
#define FONTICON       26
#define INTLICON       27
#define PORTSICON      28
#define KEYBRDICON     29
#define MOUSEICON      30
#define DATETIMEICON   31
#define OTHERICON      32
#define SOUNDICON      33
#define NETICON        34
#define WIN386ICON     35
#define POWERICON      36

#define GSM(SM) GetSystemMetrics(SM)
#define GDC(dc, index) GetDeviceCaps(dc, index)

#define FIRSTCHILD          0
#define CHILD_COLOR         0
#define CHILD_PRINTER       1
#define CHILD_FONT          2
#define CHILD_INTL          3
#define CHILD_PORTS         4
#define CHILD_KEYBOARD      5
#define CHILD_MOUSE         6
#define CHILD_DATETIME      7
#define CHILD_OTHER         8
#define CHILD_SOUND         9
#define CHILD_NETWORK      10
#define CHILD_WIN386       11
#define LASTCHILD          CHILD_NETWORK
#define CATAGORIES   	   LASTCHILD+1

#define DLG_COLOR         100
#define DLG_PRINTER       1
#define DLG_FONT          2
#define DLG_INTL          3
#define DLG_PORTS         4
#define DLG_KEYBOARD      5
#define DLG_MOUSE         6
#define DLG_DATETIME      7
#define DLG_OTHER         8
#define DLG_SOUND         9
#define DLG_NETWORK      10
#define DLG_WIN386       11

#define DLG_CONFIGURE    12
#define DLG_PRTSETUP     13
#define DLG_FONT2        14
#define DLG_INTLDATE     15
#define DLG_INTLTIME     16
#define DLG_INTLNUM      17
#define DLG_INTLCUR      18
#define DLG_PORTS2       19

#define DLG_PASSWD       20
#define DLG_NETPRN       21
#define DLG_LOGON        22
#define DLG_CONFLICT     23

#define DLG_RAINBOW      26
#define DLG_COLORSAVE    27
#define DLG_ADDFILE      28
#define DLG_UNLIST       29
#define DLG_INSTALL      30
#define DLG_REMOVEFONT   31
#define DLG_PREVIOUSCON  32
#define DLG_PORTS3       33
#define DLG_PATTERN      34
#define DLG_COLORDEFINE  35
#define DLG_TRUETYPE     36
#define DLG_RESTART      37
#define DLG_BROWSE	 38

#define CONTROLABOUT     99

/* These constants serve a dual purpose:  They are both the menu ID
   as well as the value to be passed to WinHelp.  If these values are
   changed, change the code so it passes the appropriate ContextID
   when calling WinHelp.     15 Sept 1989  Clark R. Cyr               */

#define MENU_SCHHELP     33

#define MENU_INDHELP     40
#define MENU_USEHELP     41
#define MENU_ABOUT	 50
#define MENU_EXIT        51

#define MYNUL     (LPSTR) szNull

#define OUT_OF_MEM   -1       /* current undocumented DlgBox() out of mem
				 return */
#define FOO -1		      /* for useless control ids */

#define  THE_LISTBOX	20	       /* general use */
#define  PUSH_OK	IDOK
#define  PUSH_RESET	21
#define  PUSH_CANCEL	IDCANCEL
#define  PUSH_SETUP	23
#define  EDIT_PATH	26
#define  EDIT_FILE	28
#define  PUSH_SAVEIT	29

#define  CHILDBITMAPS   50             /* Bitmaps from 50 - 59 */

#define COLORDEFS 21

#define COLOR_HUESCROLL   700	       /* color dialog */
#define COLOR_SATSCROLL   701
#define COLOR_LUMSCROLL   702
#define COLOR_HUE         703
#define COLOR_SAT         704
#define COLOR_LUM         705
#define COLOR_RED         706
#define COLOR_GREEN       707
#define COLOR_BLUE        708
#define COLOR_CURRENT     709
#define COLOR_RAINBOW     710
#define COLOR_SAVE        711
#define COLOR_REMOVE      712
#define COLOR_RESET       713
#define COLOR_TUNE        714
#define COLOR_SCHEMES     715
#define COLOR_ELEMENT     716
#define COLOR_SAMPLES     717
#define COLOR_PALETTE     718
#define COLOR_MIX         719

/* Scroll id's are order dependent, and must match the HSL & RGB order */
#define HUESCROLL         720
#define SATSCROLL         721
#define LUMSCROLL         722
#define REDSCROLL         723
#define GREENSCROLL       724
#define BLUESCROLL        725

#define VALID_ENTRY       0
#define INVALID_ENTRY     1
#define INVALID_ID        2

#define RESTART_TEXT      100

#define FIRST_COUNTRY     INTL+2   /* international strings */

#define INTL_COUNTRY        200          /* International dialog */
#define INTL_LANGUAGE       201
#define INTL_KEYBOARD       202
#define INTL_MEASUREMENT    203
#define INTL_RESET          204
#define INTL_LISTSEP        205
#define INTL_DATEACCEL      206
#define INTL_DATECHANGE     207
#define INTL_DATECHANGE2    208
#define INTL_DATESAMPLE     209
#define INTL_DATESAMPLE2    210
#define INTL_TIMEACCEL      211
#define INTL_TIMECHANGE     212
#define INTL_TIMECHANGE2    213
#define INTL_TIMESAMPLE     214
#define INTL_NUMACCEL       215
#define INTL_NUMCHANGE      216
#define INTL_NUMCHANGE2     217
#define INTL_NUMSAMPLE      218
#define INTL_CURACCEL       219
#define INTL_CURCHANGE      220
#define INTL_CURCHANGE2     221
#define INTL_CURSAMPLE      222
#define INTL_NEGSAMPLE      223
#define DATE_SEP            224
#define INTL_COUNTRY_DBASE  225
#define INTL_LANGUAGE_DBASE 226
#define INTL_KEYBOARD_DBASE 227

#define MDY               231
#define DMY               232
#define YMD               233
#define DAY_LEADINGZERO   234
#define MONTH_LEADINGZERO 235
#define CENTURY           236
#define LONG_MDY          237
#define LONG_DMY          238
#define LONG_YMD          239
#define DAYOFWEEK         240
#define DAYLONG           241
#define MONTHLONG         242
#define YEARLONG          243
#define SPACE1            244
#define SPACE2            245
#define SPACE3            246
#define LDATESAMPLE       247

#define TIME_AM           250
#define TIME_PM           251
#define TIME_12           252
#define TIME_24           253
#define TIME_NOHOUR0      254
#define TIME_HOUR0        255
#define TIME_SEP          256
#define TIME_MERIDIAN     257
#define TIME_MERIDIAN2    258

#define NUM_1000SEP       260
#define NUM_DECSEP        261
#define NUM_DECDIGITS     262
#define NUM_NOLEAD0       263
#define NUM_LEAD0         264

#define CUR_FORMAT1       270
#define CUR_FORMAT2       271
#define CUR_FORMAT3       272
#define CUR_FORMAT4       273
#define CUR_NEG           274
#define CUR_SYMBOL        275
#define CUR_DECDIGITS     276

#define LBOX_PRINTER      300	       /* printer dialog */
#define LBOX_ADDPRINTER   301
#define PRN_DEFAULT       302
#define PRN_DEFAULT2      303
#define PRN_ADD           304
#define PRN_CONFIGURE     305
#define PRN_PORTS         306
#define PRN_SETUP         307
#define PRN_REMOVE        308
#define PRN_ACTIVE        309
#define PRN_INACTIVE      310
#define PRN_SPOOLER       311
#define PRN_INSTALL       312
#define PRN_ADDPRNSTRING  313
#define PRN_NAME          314
#define PRN_DNS           315
#define PRN_TR            316
#define PRN_NETWORK       317
#define UNLIST_LB         318
#define PRN_DNSTXT        319
#define PRN_TRTXT         320
#define PRN_DOSPRINT      321
#define PRN_RESET         322
#define PRN_INSTRUCT      323

#define LBOX_INSTALLED    400	       /* font dialog */
#define FONT_STATUS       401
#define FONT_SAMPLE       402
#define ADDFONT           403
#define DELFONT           404
#define SAMPLEFRAME       405
#define FONTNAME          406
#define INSTALLFONT       407
#define FONT_DISKSPACE    408
#define FONT_TRUETYPE     409

#define FONT2_FILENAME    410
#define FONT2_CURDIR      411
#define FONT2_DIRS        412
#define FONT2_FILESSINGLE 413
#define FONT2_FILESMULTI  414
#define FONT2_FILENAMELABEL   415
#define FONT2_FILESLABEL  416
#define FONT2_DISKSPACE   417
#define FONT_REMOVEMSG    418
#define FONT_REMOVECHECK  419
#define FONT_TRUETYPEONLY 420

#define  CLICKMIN    100      /* milliseconds */
#define  CLICKMAX    900
#define  CLICKSUM    (CLICKMIN+CLICKMAX)
#define  CLICKRANGE  (CLICKMAX-CLICKMIN)

#define MOUSE_SWAP        500
#define MOUSE_LFRAME      501
#define MOUSE_RFRAME      502
#define MOUSE_LEFT        503
#define MOUSE_RIGHT       504
#define MOUSE_OUTLINE     505
#define MOUSE_LBUTTON     506
#define MOUSE_RBUTTON     507
#define MOUSE_NAME        508
#define MOUSE_TRAILS      509

#define MOUSE_DBLCLKFRAME 529
#define MOUSE_DBLCLK      530
#define MOUSE_CLICKSCROLL 531
#define MOUSE_SPEEDSCROLL 532
#define MOUSE_GEARS       533
#define MOUSE_GEAR1       534
#define MOUSE_GEAR2       535
#define MOUSE_GEAR3       536
#define MOUSE_GEAR4       537
#define MOUSE_GEAR5       538
#define MOUSE_GEARSCROLL  539

#define KSPEED_EDIT       600
#define KSPEED_SCROLL     601
#define KSPEED_MODEL      602
#define KDELAY_SCROLL     603

#define NET_USERNAME      610
#define NET_LOGON         611
#define NET_LOGOFF        612
#define NET_SETTINGS      613
#define NET_PASSWD        614
#define NET_PRNS          615

#define LOGON_USER        620
#define LOGON_PASSWD      621
#define LOGON_CLEAR       622

#define PASSWD_OLD        625
#define PASSWD_NEW        626
#define PASSWD_NEW2       627

#define NETPRN_LPT1       630
#define NETPRN_LPT2       631
#define NETPRN_LPT3       632
#define NETPRN_LPT4       633
#define NETPRN_PORT       634
#define NETPRN_PATH       635
#define NETPRN_PASSWD     636
#define NETPRN_CONNECT    637
#define NETPRN_DISCON     638
#define NETPRN_SHOWPASSWD 639
#define NETPRN_BROWSE     640
#define NETPRN_RECON      641
#define NETPRN_PREV       642
#define NETPRN_ADDPREV    643
#define NETPRN_DELPREV    644

/* Order of HOUR, MINUTE, SECOND, MONTH, DAY, YEAR critical */
#define DATETIME          700
#define DATETIME_HOUR     701
#define DATETIME_MINUTE   702
#define DATETIME_SECOND   703
#define DATETIME_MONTH    704
#define DATETIME_DAY      705
#define DATETIME_YEAR     706
#define DATETIME_DSEP1    707
#define DATETIME_DSEP2    708
#define DATETIME_TSEP1    709
#define DATETIME_TSEP2    710
#define DATETIME_DARROW   711
#define DATETIME_TARROW   712
#define DATETIME_AMPM     713
#define DATEBOX           714
#define TIMEBOX           715

#define WIN386_PORTS       900
#define WIN386_ALWAYS      901
#define WIN386_NEVER       902
#define WIN386_DELAY       903
#define WIN386_DELAYSEC    904
#define WIN386_DLYSCROLL   905
#define WIN386_MINSLICE    906
#define WIN386_SLICESCROLL 907
#define WIN386_FOREGRD     908
#define WIN386_FGSCROLL    909
#define WIN386_BACKGRD     910
#define WIN386_BGSCROLL    911
#define WIN386_EXCLUSIVE   912

#define OTHER_SS          950
#define OTHER_MINUTES     951
#define OTHER_MINSCROLL   952
#define OTHER_BEEP        953
#define OTHER_BORDER      954
#define OTHER_BDRSCROLL   955
#define OTHER_GRID        956
#define OTHER_GRIDSCROLL  957
#define OTHER_BLINK       958
#define OTHER_CURSOR      959
#define OTHER_SAVER       960
#define OTHER_SAVERTIME   961
#define OTHER_SAVERSCROLL 962
#define OTHER_TEST        963
#define OTHER_SETUP       964

#define BLINK       1000

#define CURSORMIN   200
#define CURSORMAX   1200
#define CURSORSUM   (CURSORMIN+CURSORMAX)
#define CURSORRANGE (CURSORMAX-CURSORMIN)

#define LEFTBOXX    16
#define LEFTBOXY    27
#define LEFTMOUSEX  22
#define LEFTMOUSEY  41
#define RIGHTBOXX   33
#define RIGHTBOXY   27
#define RIGHTMOUSEX 40
#define RIGHTMOUSEY 41

#if 0

/* The following was replaced as a result of a new COMM port Dialog.  The
   new dialog was added as part of the 3.1 upgrade by C. Stevens, Oct. 90 */

/* The following items in the comm ports dlg must be a contiguous block of IDs
   from COMMSET_FIRST to COMMSET_LAST.
   Similarly for COMMPORT_FIRST to COMMPORT_LAST.
   The order within the "settings" range is expected to be
      parity
      word length
      stop bits
      handshaking
   The order within ports is unimportant.
*/
#define  PAR_EVEN	801                 /* Even parity */
#define  PAR_ODD	802                 /* Odd parity */
#define  PAR_NONE	803                 /* No parity */
#define  PAR_MARK       804                 /* Mark parity */
#define  PAR_SPACE      805                 /* Space parity */
#define  WDLEN4 	806
#define  WDLEN5 	807
#define  WDLEN6 	808
#define  WDLEN7 	809
#define  WDLEN8 	810
#define  STOPBITS1	811		    /* One stop bit */
#define  STOPBITS15	812		    /* 1.5 stop bits */
#define  STOPBITS2	813		    /* Two stop bits */
#define  SHAKE_HWARE	814
#define  SHAKE_NONE	815
#define  SHAKE_XONOFF	816

#define  BAUDEDIT       818
#define  BAUD           819
#define  BAUD110        820
#define  BAUD300        821
#define  BAUD1200       822
#define  BAUD2400       823
#define  BAUD4800       824
#define  BAUD9600       825
#define  BAUD19200      826
#define  BAUDSPECIAL    827
#define  FIRSTBAUD      820
#define  LASTBAUD       827

#define  COMMSET_FIRST  PAR_EVEN
#define  COMMSET_LAST   SHAKE_XONOFF

#else

#define PORT_BAUDRATE   800
#define PORT_DATABITS   801
#define PORT_PARITY     802
#define PORT_STOPBITS   803
#define PORT_FLOWCTL    804
#define PORT_ADVANCED   805
#define PORT_BASEIO     806
#define PORT_IRQ        807
#define PORT_SPINNER    808

#endif

#define  PORT_SETTING	828
#define  PORT_TITLE	829

#define  PORT_COM1RECT	830
#define  PORT_COM2RECT	831
#define  PORT_COM3RECT	832
#define  PORT_COM4RECT	833

#define  PORT_COM1	834
#define  PORT_COM2	835
#define  PORT_COM3	836
#define  PORT_COM4	837


#if 0

/* The following was moved into cpport.c by C. Stevens, Oct. 90 */

#define DEF_BAUD     2   /* 1200 */ /* DEFINE DEFAULT CHOICES */
#define DEF_WORD     WDLEN8
#define DEF_PARITY   PAR_NONE
#define DEF_STOP     STOPBITS1
#define DEF_PORT     0
#define DEF_SHAKE    SHAKE_NONE

#endif

/* Flags for ReadLine */
#define RL_MORE_MEM       -1
#define RL_SECTION_END    -2

/* Flags for FillLBPorts */
#define LBPORT            0
#define CBPORT            1
#define COMPORTS          2
#define LPTPORTS          4
#define OTHERPORTS        8
#define NULLPORTFLAG   0x10
#define FANCY	       0x20

/* indicies into the winini string array rglpszWinIni[]. 17-Sep-1987. */
#define WININIWINDOWS     0
#define WININICOLORS      1
#define WININIDEVICES     2
#define WININIFONTS       3
#define WININIPORTS       4
#define WININIINTL        5
#define WININIDESKTOP     6
#define WININITRUETYPE    7
#define CWININIENTRIES    8
#define CBWININIENTRIES   56

/* From dmdlgs.h (DeskMan project) */
#define IDD_TEXT		99
#define IDD_PATTERN		101
#define IDD_PATTERNCOMBO	102
#define IDD_EDITPATTERN 	103
#define IDD_WALLPAPER		104
#define IDD_WALLCOMBO		105
#define IDD_WALLFILE		106
#define IDD_CENTER		107
#define IDD_TILE		108
#define IDD_ADDPATTERN		109
#define IDD_CHANGEPATTERN       110
#define IDD_DELPATTERN		111
#define IDD_PATH		112
#define IDD_GRIDGRAN		113
#define IDD_GRIDGRANSCROLL	114
#define IDD_PATSAMPLE           115
#define IDD_ICONSPACE		116
#define IDD_ICONSPACESCROLL	117
#define IDD_ICONWRAP		118
#define IDD_HELP		119
#define IDD_BROWSE		120
#define IDD_FASTSWITCH		121
#define IDD_YESALL		122

/* Special Messages for SETUP */
#define CP_SETFOCUS           (WM_USER + 0x0401)
#define CP_KILLFOCUS          (WM_USER + 0x0402)

/* Special Messages for SETUP */
#define CP_SETUPPRN           (WM_USER + 401)
#define CP_SETUPHELP          (WM_USER + 402)
#define CP_SETUPFONT          (WM_USER + 403)

/* wParams for CP_SETUPHELP message */
#define CPHELP_INSTALLED 1	// a printer has been installed
#define CPHELP_CONFIGIN  2	// now the Connections... dialog
#define CPHELP_CONFIGOUT 3	// we have returned from Connections...
#define CPHELP_SETUPIN   4	// user has pressed Setup...
#define CPHELP_SETUPOUT  5	// user has returned from Setup...

#define LPMIS LPMEASUREITEMSTRUCT
#define LPDIS LPDRAWITEMSTRUCT
#define LPCIS LPCOMPAREITEMSTRUCT

extern VOID  FAR PASCAL Remove(LPSTR);
extern BOOL  FAR PASCAL FileMove(PSTR pFrom, PSTR pTo);
extern DWORD FAR PASCAL GetFileTime(int);
extern VOID  FAR PASCAL SetFileTime(int, DWORD);

#define PATHMAX 158        /* path length max - used for Get...Directory() calls */
                           /*    == 144 + slash + 8.3 + null                     */
#define DESCMAX 129	      /* max description in newexe header */
#define MODNAMEMAX 20	   /* max module name in newexe header */


typedef struct {
    char name[PATHMAX];
    char desc[DESCMAX];
    char ModName[MODNAMEMAX];
    int ModType;
    } BUFTYPE;
typedef BUFTYPE NEAR *PBUFTYPE, FAR *LPBUFTYPE;

/* Suffix length + NULL terminator */
#define TIMESUF_LEN   9

typedef struct            /* International section description */
  {
    char   sCountry[24]; /* Country name */
    int    iCountry;     /* Country code (phone ID) */
    int    iDate;	 /* Date mode (0:MDY, 1:DMY, 2:YMD) */
    int    iTime;        /* Time mode (0: 12 hour clock, 1: 24 ) */
    int    iTLZero;      /* Leading zeros for hour (0: no, 1: yes) */
    int    iCurFmt;      /* Currency mode(0: prefix, no separation
     				      1: suffix, no separation
     				      2: prefix, 1 char separation
     				      3: suffix, 1 char separation) */

    int    iCurDec; 	     /* Currency Decimal Place */
    int    iNegCur;          /* Negative currency pattern
                                 ($1.23), -$1.23, $-1.23, $1.23-, etc. */
    int    iLzero;	     /* Leading zeros of decimal (0: no, 1: yes) */
    int    iDigits;          /* Significant decimal digits */
    int    iMeasure;	     /* Metric 0; British 1 */
    char   s1159[TIMESUF_LEN];     /* Trailing string from 0:00 to 11:59 */
    char   s2359[TIMESUF_LEN];     /* Trailing string from 12:00 to 23:59 */
    char   sCurrency[6];     /* Currency symbol string */
    char   sThousand[4]; /* Thousands separator string */
    char   sDecimal[4];  /* Decimal separator string */
    char   sDateSep[4];     /* Date separator string */
    char   sTime[4];     /* Time separator string */
    char   sList[4];     /* List separator string */
    char   sLongDate[80];
    char   sShortDate[80];
    char   sLanguage[4];
    short  iDayLzero;    /* Day Leading zero for Short Time format */
    short  iMonLzero;    /* Month Leading zero for Short Time format */
    short  iCentury;     /* Display full century in Short Time format */
    short  iLDate;       /* Long Date mode (0:MDY, 1:DMY, 2:YMD) */
  } INTLSTRUCT;
typedef INTLSTRUCT FAR *LPINTL;
typedef INTLSTRUCT NEAR *PINTL;


#define COPY_CANCEL        0
#define COPY_SELF         -1
#define COPY_NOCREATE     -2
#define COPY_DRIVEOPEN    -3
#define COPY_NODISKSPACE  -4
#define COPY_NOMEMORY     -5

extern short  FAR PASCAL Copy(HANDLE, LPSTR, LPSTR);
extern void   FAR PASCAL HourGlass(BOOL);
extern int    FAR PASCAL GetSection(LPSTR, LPSTR, LPHANDLE);
extern HANDLE FAR PASCAL FindRHSIni(LPSTR, LPSTR, LPSTR);
extern HANDLE FAR PASCAL FindRHSInf(LPSTR, LPSTR);


#define  SEEK_BEG 0
#define  SEEK_CUR 1
#define  SEEK_END 2

extern void  FAR PASCAL SendWinIniChange(short);
extern void  FAR PASCAL ErrMemDlg(HWND);
extern void  FAR PASCAL ErrWinDlg(HWND);
extern void  FAR PASCAL BorderRect( HDC, LPRECT, HBRUSH );
extern short FAR PASCAL myatoi( LPSTR );

#ifndef NOARROWS
typedef struct
  {
    short lineup;             /* lineup/down, pageup/down are relative */
    short linedown;           /* changes.  top/bottom and the thumb    */
    short pageup;             /* elements are absolute locations, with */
    short pagedown;           /* top & bottom used as limits.          */
    short top;
    short bottom;
    short thumbpos;
    short thumbtrack;
    BYTE  flags;              /* flags set on return                   */
  } ARROWVSCROLL;
typedef ARROWVSCROLL NEAR     *NPARROWVSCROLL;
typedef ARROWVSCROLL FAR      *LPARROWVSCROLL;

#define UNKNOWNCOMMAND 1
#define OVERFLOW       2
#define UNDERFLOW      4

#endif

#ifndef NOCOLOR
BOOL RemoveMsgBox(HWND, LPSTR, WORD);
#endif

/* The following inserted to add DOS findfirst/findnext support.  The 
   low level routines are contained in doscall.asm.  These additions made
   by C. Stevens, Oct. 90 */

#define ATTR_READWRITE	    0x0000
#define ATTR_READONLY	    0x0001
#define ATTR_HIDDEN	    0x0002
#define ATTR_SYSTEM	    0x0004
#define ATTR_VOLUME	    0x0008
#define ATTR_DIR	    0x0010
#define ATTR_ARCHIVE	    0x0020
#define ATTR_USED	    0x003F
#define ATTR_PARENT	    0x0040	// my hack DTA bits
#define ATTR_RWA	    (ATTR_READWRITE | ATTR_ARCHIVE)
#define ATTR_ALL	    (ATTR_READONLY | ATTR_HIDDEN | ATTR_SYSTEM | ATTR_DIR | ATTR_ARCHIVE)
#define ATTR_PROGRAMS	    0x0100
#define ATTR_DOCS	    0x0200
#define ATTR_OTHER	    0x0400
#define ATTR_EVERYTHING     (ATTR_ALL | ATTR_PROGRAMS | ATTR_DOCS | ATTR_OTHER | ATTR_PARENT)
#define ATTR_DEFAULT	    (ATTR_EVERYTHING & ~(ATTR_HIDDEN | ATTR_SYSTEM))

#define ATTR_RETURNED	    0x0080	/* used in DTA's by copy */

/*--------------------------------------------------------------------------*/
/*  DOS Disk Transfer Area Structure -					    */
/*--------------------------------------------------------------------------*/

typedef struct tagDOSDTA
  {
    BYTE	    Reserved[21];		    /* 21 */
    BYTE	    Attrib;			    /* 22 */
    WORD	    Time;			    /* 24 */
    WORD	    Date;			    /* 26 */
    DWORD	    Length;			    /* 30 */
    char	    szName[13];	    /* 43 */
    char	    buffer[5];			    /* 48 */
  } DOSDTA;
typedef DOSDTA	     *PDOSDTA;
typedef DOSDTA	 FAR *LPDOSDTA;


/* The important portion of the DTA for Directory Entries. */
typedef struct tagDTADATA
  {
    BYTE	    Attrib;
    WORD	    Time;
    WORD	    Date;
    DWORD	    Length;
    char	    szName[13];
    char	    iBitmap;
  } DTADATA;
typedef DTADATA     *PDTADATA;
typedef DTADATA FAR *LPDTADATA;


// hey, how about decarying some of our globals in a common include
// file so we don't have to do it in every fucking module!  what
// a novel software engineering idea!

/* Globals for file installation
 */
extern PSTR pszWinDir;
extern PSTR pszSysDir;
extern PSTR pszSystemIniPath;
extern PSTR pszCtlIni;

extern char szSharedDir[PATHMAX];

extern char szFonts[];
extern char szDesktop[];
extern char szBoot[];
extern char szSYSTEMINI[];
extern char szMOUSEDRV[];
extern char szSETUPINF[];
extern char szSCRNSAVEEXE[];
extern char szScreenSaveActive[];
extern char szDevices[];
extern char szPorts[];
extern char szWindows[];
extern HANDLE hInst;
extern BOOL bMouse, bMouseCapture;
extern BOOL bCursorLock;
extern char szGenErr[133];
extern char szErrMem[133], szCtlPanel[30];
extern char szSetupInfPath[PATHMAX];
extern char szDefNullPort[20];
extern char szOnString[10], szNull[1];
extern char szFON[];
extern char szFOT[];
extern char szTTF[];
extern char szTrueType[];
extern char szComma[];


extern short nDisk;
extern char szDrv[130];
extern char szDirOfSrc[PATHMAX];
extern short wDateTime[7];
extern short wPrevDateTime[7];
extern HWND hSetup;

extern FARPROC lpprocFont2;
extern INTLSTRUCT Current;
extern INTLSTRUCT IntlDef;

#define NUM_NEG_PAT	11
#define NUM_CUR_PAT	2
#define NUM_SYM_PAT	4

extern char *pszCurPat[NUM_CUR_PAT];
extern char *pszNegCurPat[NUM_NEG_PAT];
extern char *pszSymPlacement[NUM_SYM_PAT];



// hey, function prototypes.  all the convienences of a modern programming
// language.  lets use them!


/* cpintl.c */

WORD  FAR PASCAL NameFromInf(LPSTR pszName, LPSTR pszInf);
void  FAR PASCAL ParseLDF(LPSTR pszLDate, LPLDF pLDF);

/* cpprn.c */
extern BOOL fSpoolerCalling;
extern HWND hwndNetPrnDlg;
extern HWND hwndMainPrnDlg;

typedef struct tagPRNINFO
  {
    int nDNS;
    int nTR;
    char szDriver[16];
    WORD wPortOffset;
    WORD wNameOffset;
  } PRNINFO ;

LPSTR FAR PASCAL BackslashTerm(LPSTR lpszPath);
void FAR PASCAL DeletePrn(HWND hPrnList, int index);
int FAR PASCAL FindPrn(HWND hPrnList, PRNINFO *pPrnInfo);
int FAR PASCAL AddPrn(HWND hPrnList, PRNINFO *pPrnInfo);
HANDLE FAR PASCAL GetPrnInfo(HWND hPrnList, int index);

/* cpsetup.c */

extern HANDLE FAR PASCAL ReadSetupInf(LPSTR);
extern WORD   FAR PASCAL ReadSetupInfCB(LPSTR pszSection, WORD (FAR PASCAL *lpfnNextLine)(LPSTR, LPVOID), LPVOID pData);
extern int    FAR PASCAL ReadSetupInfIntoLBs(HWND hLBName, HWND hLBDBase, WORD wAddMsg, LPSTR pszSection, WORD (FAR PASCAL *lpfnGetName)(LPSTR, LPSTR));

/* utiltext.c */

extern DWORD FAR PASCAL AddStringToObject(DWORD, LPSTR, WORD);
#define ASO_GLOBAL  0x0001
#define ASO_FIXED   0x0002
#define ASO_EXACT   0x0004
#define ASO_COMPACT 0x0008

extern void FAR GetDate (void);
extern void FAR GetTime (void);
extern void FAR SetDate (void);
extern void FAR SetTime (void);

/* util.c */

int FAR PASCAL DoDialogBoxParam(int nDlg, HWND hParent, FARPROC lpProc,
      DWORD dwHelpContext, DWORD dwParam);
int FAR PASCAL lstrpos(LPSTR,char);
int FAR PASCAL lstrncmp(LPSTR,LPSTR,int);
LPSTR FAR PASCAL strscan(LPSTR, LPSTR);
void FAR PASCAL StripBlanks(LPSTR);
HANDLE FAR PASCAL Careful(LPSTR lpFileName, LPSTR lpDestDir);
void FAR PASCAL itoa(int intValue, LPSTR lpStr);


extern short FAR PASCAL ArrowVScrollProc(short wScroll, short nCurrent, LPARROWVSCROLL lpAVS);
extern BOOL FAR PASCAL OddArrowWindow(HWND);

void FAR PASCAL CPHelp(HWND hwnd);
extern WORD	wHelpMessage;		// stuff for help
extern WORD	wBrowseMessage;		// stuff for help
extern WORD	wMenuID;
extern DWORD	dwMenuBits;
extern DWORD	dwContext;
extern FARPROC	lpfpNextHook;

extern char szYes[];
extern char szNo[];

/* cpfont.c */

int FAR PASCAL MyOpenSystemFile(LPSTR lpName, LPOFSTRUCT pof, WORD wFlags);
int FAR PASCAL OpenFileWithShare(LPSTR lpszFile, LPOFSTRUCT pof, WORD wFlags);

/* cpfont3.c */
extern int FAR cdecl MyMessageBox(HWND hWnd, WORD wText, WORD wCaption, WORD wType, ...);

extern WORD NEAR PASCAL FileLength(LPSTR);
extern void NEAR PASCAL WriteTTCapabilities(LPSTR szFilePath, LPSTR pszFileName, BOOL bWriteOrNull);
extern int  FAR  PASCAL ConstructTTFONFile(LPSTR szFilePath, LPSTR szFileName, LPSTR szDesc);

short FAR PASCAL IsTrueType(LPBUFTYPE lpFile);
short FAR PASCAL IsNewExe(LPBUFTYPE);

void FAR PASCAL AddBackslash(LPSTR lpszFile);
BOOL FAR PASCAL ValidFontFile(LPSTR szFile, LPSTR szDesc, BOOL FAR *lpbTrueType);

LPDOSDTA FAR PASCAL DosGetDTAAddress (void);
void FAR PASCAL DosSetDTAAddress (LPDOSDTA);
BOOL FAR PASCAL DosFindFirst(LPSTR,WORD);
BOOL FAR PASCAL DosFindNext(void);
BOOL FAR PASCAL SetCurrentDirectory(LPSTR);

int FAR PASCAL SetupCommPort(HWND hDlg, int i);
short FAR PASCAL FillLBWithPorts(HWND hLB, WORD wFlags);

/* instfls.c */
typedef int (FAR PASCAL *INSTALL_PROC)(HWND hDlg, WORD wMsg, int i,
      LPSTR FAR *pszFiles, LPSTR lpszDir);
#define IFF_CHECKINI  0x0001
#define IFF_SRCANDDST 0x0002

#define IF_ALREADY_INSTALLED 1
#define IF_ALREADY_RUNNING 2
#define IF_JUST_INSTALLED 3

PSTR FAR PASCAL CopyString(LPSTR szStr);
PSTR FAR PASCAL MyLoadString(WORD wId);
LPSTR FAR PASCAL CpyToChr(LPSTR pDest, LPSTR pSrc, char cChr, int iMax);
VOID FAR PASCAL GetDiskAndFile(LPSTR pszInf, int FAR *nDsk, LPSTR pszDriver, WORD wSize);
DWORD FAR PASCAL InstallFiles(HWND hwnd, LPSTR FAR *pszFiles, int nCount, 
      INSTALL_PROC lpfnNewFile, WORD wFlags);

/* cpl.c */
VOID FAR PASCAL DoNetworkConnects(HWND hDlg, LPSTR pszPort);

extern void  FAR PASCAL ChangeFilePart(LPSTR pFullPath, LPSTR pNewFile);
extern void  FAR PASCAL StringToPrn(LPSTR szPrnInfo, short FAR *nPrnArray);
extern short FAR PASCAL FindPrnDriver(LPSTR pszDriver, BOOL bAdd);
extern short FAR PASCAL OpenSetupInf(VOID);
extern DWORD FAR PASCAL FindSection(short fh, LPSTR pszSect);
extern BOOL  FAR PASCAL FindPrnDrivers(HANDLE hDlg, HWND hListPrinter);

extern short FAR PASCAL FillFromControlIni(HWND hLBox, LPSTR pszSection, short nAddMsg);
extern short FAR PASCAL GetQuote(LPSTR, LPSTR, LPSTR);


int FAR PASCAL SetCurrentDirectory(LPSTR lpDir);

