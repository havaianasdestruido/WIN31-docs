/****************************************************************************/
/*									    */
/*  CLOCK.H -								    */
/*									    */
/*	Windows Clock Include File					    */
/*									    */
/****************************************************************************/

/*--------------------------------------------------------------------------*/
/*  Typedefs and Structures						    */
/*--------------------------------------------------------------------------*/

/* Don't change without updating GETTIME.ASM. */
typedef struct tagTIME
  {
    int     hour;   /* 0 - 11 hours for analog clock */
    int     hour12; /* 12 hour format */
    int     hour24; /* 24 hour format */
    int     minute;
    int     second;
    int     ampm;   /* 0 - AM , 1 - PM */
  } TIME;

typedef struct tagDATE
  {
    int     day;
    int     month;
    int     year;
  } DATE;

typedef struct tagCLOCKDISPSTRUCT
  {
    /* Clock display format for main window/icon outut */
    /* either  IDM_ANALOG, or IDM_DIGITAL */
    WORD    wFormat;

    /* flags */
    BOOL    bIconic, bNoSeconds, bNoTitle, bTopMost, bNoDate;

    /* X and Y offset within client area of window
     * or icon where digital clock will be displayed */
    int nPosY, nPosHr, nPosSep1, nPosMin, nPosSep2, nPosSec, nPosAMPM;
    int nSizeChar, nSizeSep, nSizeY, nSizeAMPM;
    int nPosDateX, nPosDateY, nSizeDateX, nSizeDateY;

    /* size of shadow offset, in pixels. If 0, no shadow */
    WORD    wShdwOff;

    /* handle to offscreen bitmap for fast painting of shadowed digits */
    HBITMAP hBitmap;

    /* buffer to hold the win.ini international indicators
     * for 1159, and 2359 AM/PM 12 hour time format.
     * szAMPM[0] holds AM, szAMPM[1] holds PM indicator */
    char    szAMPM[2][7];

    /* intl time format (like DOS) 0 - 12 hour, 1 - 24 hour */
    WORD    wTimeFormat;

#define MAX_DATE_LEN	15
    char    szDateFmt[ MAX_DATE_LEN ];
    char    szDate[ MAX_DATE_LEN ];
    int     nDateLen;
#define MAX_TIME_LEN	15
    char    szTimeFmt[ MAX_TIME_LEN ];
    int     nTimeLen;

    /* intl time seperator character */
    char    cTimeSep;
  } CLOCKDISPSTRUCT, *PCLOCKDISPSTRUCT;


/*--------------------------------------------------------------------------*/
/*  Function Templates							    */
/*--------------------------------------------------------------------------*/

void NEAR GetTime(TIME *);
void NEAR ConvTime(TIME *);
void NEAR GetDate(DATE *);

void NEAR PASCAL PrepareSavedWindow( PSTR, PRECT );
void NEAR PASCAL ParseSavedWindow(PSTR, PRECT );
void NEAR PASCAL PrepareSavedFlags( PSTR, PCLOCKDISPSTRUCT );
void NEAR PASCAL ParseSavedFlags( PSTR, PCLOCKDISPSTRUCT );

LONG FAR PASCAL ClockWndProc(HWND, WORD, WORD, LONG);


/*--------------------------------------------------------------------------*/
/*  Constants								    */
/*--------------------------------------------------------------------------*/

    /* Main Menu ID defines */

#define IDM_ANALOG	 1
#define IDM_DIGITAL	 2
#define IDM_SETFONT	 3
#define IDM_ABOUT	 4
#define IDM_TOPMOST	 5  /* actually in system menu */
#define IDM_NOTITLE	 6
#define IDM_SECONDS	 7
#define IDM_DATE	 8

/* Temp ID for dialogs. */
#define ID_JUNK     0xCACC

    /* String Resource definitions */

#define IDS_APPNAME	 2
#define IDS_DATA	 4
#define IDS_TOOMANY	 6
#define IDS_FONTFILE	 8
#define IDS_TOPMOST	 9

#define IDS_INTL	10
#define IDS_ITIME	12
#define IDS_S1159	14
#define IDS_S2359	16
#define IDS_STIME	18
#define IDS_CLKFORMAT	20
#define IDS_FONTCHOICE	22
#define IDS_SDATEFMT	24
#define IDS_DFLTDATEFMT 25

#define IDS_1159	26
#define IDS_2359	28
#define IDS_TIMESEP	30
#define IDS_USNAME	32
#define IDS_INIFILE	34

#define IDD_FONT	100

#define HOURSCALE       65
#define MINUTESCALE     80
#define HHAND           TRUE
#define MHAND           FALSE
#define SECONDSCALE     80
#define MAXBLOBWIDTH    25
#define BUFLEN          30
#define REPAINT         0
#define HANDPAINT       1

#define UPDATE			0
#define REDRAW			1

#define OPEN_TLEN		  450    /* < half second */
#define ICON_TLEN		20000    /* 20 seconds    */
