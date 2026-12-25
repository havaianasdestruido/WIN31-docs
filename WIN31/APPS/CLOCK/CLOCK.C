/*
 *  CLOCK.C - Windows Clock                               
 * 
 */

#ifdef OS2
// Optimize for size, not speed
#pragma optimize("t",off)
#endif

#define WIN31

/* get rid of stuff from windows.h */
#define NOGDICAPMASKS
#define NOICONS
#define NOKEYSTATES
#define NOATOM
#define NOCLIPBOARD
#define NODRAWTEXT
#define NOMETAFILE
#define NOOPENFILE
#define NOSCROLL
#define NOSOUND
#define NOWH
#define NOPROFILER
#define NODEFERWINDOWPOS
#define NODRIVERS
#define NODBCS
#define NOSYSPARAMSINFO

#include "windows.h"
#include "clock.h"
#include "shellapi.h"
#include "commdlg.h"

extern int FAR PASCAL ShellAbout(HWND hWnd, LPSTR szApp, LPSTR szOtherStuff, HICON hIcon);

BOOL    bFirst     = TRUE;
BOOL    bColor     = TRUE;
BOOL	bNewFont   = TRUE;

CLOCKDISPSTRUCT ClockDisp;

HANDLE  hInst;
HWND    hWindow;
HANDLE  hcirTab;

HBRUSH  hbrColorWindow;
HBRUSH	hbrForeground;
HBRUSH	hbrBlobColor;
HFONT	hFont = NULL;
HFONT	hFontDate = NULL;
HPEN	hpenForeground;
HPEN	hpenShadow;
HPEN	hpenBackground;
HPEN	hpenBlobHlt;
HPEN	hpenRed;
HCURSOR hCurWait;

int	nLeadZero   = 0;
int     TimerID     = 1;    /* number used for timer-id */
int     clockRadius;
int     HorzRes;
int     VertRes;

int    aspectD;
int    aspectN;

char	szBuffer[BUFLEN];    /* buffer for stringtable stuff */
char	szAppName[BUFLEN];
char    szIniFile[20];
char    szSection[30];
char	szFontFileKey[20];

/* win.ini strings...   Don't internationalize */
char    szMaximized[] = "Maximized";
char    szOptions[]   = "Options";
char    szPosition[]  = "Position";
char    szNoShadow[]  = "NoShadow";

LOGFONT    FontStruct;

POINT   clockCenter;
POINT FAR *lpcirTab;

TIME    oTime;
DATE	oDate;

RECT    clockRect;
RECT    rCoordRect;

#define FNOSHAD_MONOCHROME 1
#define FNOSHAD_USERSAYSNO 2

#define MINDESIREDHEIGHT 3

short    fNoShadow = 0;

#define bDisplayDate	(!ClockDisp.bNoDate && !ClockDisp.bIconic)

/*
 *  Function Prototypes
 */

int NEAR PASCAL WinMain(HANDLE hInstance,HANDLE hPrev,LPSTR lpszCmdLine,int cmdShow);

LONG FAR PASCAL  ClockWndProc(register HWND hWnd,WORD message,WORD wParam,LONG lParam);

void NEAR PASCAL ClockCreate(HWND hWnd);
BOOL NEAR PASCAL ClockInit(HANDLE hInstance);
void NEAR PASCAL ClockPaint(HWND hWnd, register HDC hDC, int hint);
void NEAR PASCAL ClockSize(register HWND hWnd,int newWidth,int newHeight,WORD SizeWord);
void NEAR PASCAL ClockTimer(HWND hWnd, WORD msg);
void NEAR PASCAL ClockTimerInterval( HWND hWnd );
void NEAR PASCAL CompClockDim(void);
void NEAR PASCAL CreateTools(void);
void NEAR PASCAL DeleteTools(void);
void NEAR PASCAL DrawFace(HDC hDC);
void NEAR PASCAL DrawFatHand(register HDC hDC, int pos, HPEN hPen, BOOL hHand);
void NEAR PASCAL DrawHand(register HDC hDC, int pos, HPEN hPen, int scale, int patMode);
void NEAR PASCAL DrawIconBorder(HWND hWnd, register HDC hDC);
void NEAR PASCAL FormatDateStr( DATE *pDate, BOOL bRealShort );
void NEAR PASCAL FormatInit(register HANDLE hInstance, BOOL fModeChange);
void NEAR PASCAL FormatTimeStr();
void NEAR PASCAL PrintShadowText( register HDC hDC, int nx, int ny, int sizex, int sizey, PSTR pszStr, int nStrLen, HDC hOffScrnDC );
void NEAR PASCAL ResetWinTitle( HWND hWnd );
void NEAR PASCAL SaveClockOptions( HWND hWnd );
void NEAR PASCAL SetMenuBar( HWND hWnd );
void NEAR PASCAL SizeFont(HWND hWnd, int newHeight, int newWidth );


/*
 *  CreateTools() 
 */

void NEAR PASCAL CreateTools(void)

{
  hbrForeground  = CreateSolidBrush(GetSysColor(COLOR_BTNSHADOW));
  hbrColorWindow = CreateSolidBrush(GetSysColor(COLOR_BTNFACE));
#define BLOB_COLOR  RGB( 0,128,128 )
  hbrBlobColor	 = CreateSolidBrush( BLOB_COLOR );
  hpenForeground = CreatePen(0, 1, GetSysColor(COLOR_WINDOWTEXT));
  hpenShadow	 = CreatePen(0, 1, GetSysColor(COLOR_BTNSHADOW));
  hpenBackground = CreatePen(0, 1, GetSysColor(COLOR_BTNFACE));
  hpenBlobHlt	 = CreatePen(0, 1, RGB( 0,255,255 ) );
  hpenRed	 = CreatePen(0, 1, RGB( 255, 0, 0 ) );
  hCurWait	 = LoadCursor( NULL, IDC_WAIT );
}


/*
 *  DeleteTools() 
 */

void NEAR PASCAL DeleteTools(void)

{
  DeleteObject(hbrForeground);
  DeleteObject(hbrColorWindow);
  DeleteObject(hbrBlobColor);
  DeleteObject(hpenForeground);
  DeleteObject(hpenShadow);
  DeleteObject(hpenBackground);
  DeleteObject(hpenBlobHlt);
  DeleteObject(hpenRed);
}

/*
 * FormatDateStr() - prepare the formatted date string
 *
 * parameters:
 *  DATE *pDate - structure contains current date
 *  BOOL bRealShort - if TRUE, the year is not added to the string (ie:
 *		      only use the day and the month)
 *
 * This will format the given date according to the format in
 * ClockDisp.szDateFmt, and place the result in ClockDisp.szDate.
 * The format string is a template, containing the following fields:
 * d or dd - day. a single d means suppress leading 0
 * M or MM - month. single M = suppress leading 0
 * yy or yyyy - year. double y means no century
 * anything else is assumed to be a separator, and is copied directly into
 * the formatted string.
 * (Note: this is the exact format used by control panel)
 *
 * Separators are suppressed if they either start or end the string.
 */

void NEAR PASCAL FormatDateStr( DATE *pDate, BOOL bRealShort )
{
register int i=0, j=0;
BOOL bLead;
char cSep;

    while( ClockDisp.szDateFmt[i] && (j < MAX_DATE_LEN-1) )
    {
	bLead = FALSE;
	switch( cSep = ClockDisp.szDateFmt[i++] ) {
	    case 'd':
		if( ClockDisp.szDateFmt[i] == 'd' )
		{
		    bLead = TRUE;
		    i++;
		}
		if( bLead || (pDate->day / 10) )
		    ClockDisp.szDate[j++] = '0' + pDate->day / 10;
		ClockDisp.szDate[j++] = '0' + pDate->day % 10;
	    break;

	    case 'M':
		if( ClockDisp.szDateFmt[i] == 'M' )
		{
		    bLead = TRUE;
		    i++;
		}
		if( bLead || (pDate->month / 10) )
		    ClockDisp.szDate[j++] = '0' + pDate->month / 10;
		ClockDisp.szDate[j++] = '0' + pDate->month % 10;
	    break;

	    case 'y':
		i++;
		if( ClockDisp.szDateFmt[i] == 'y' )
		{
		    bLead = TRUE;
		    i+=2;
		}
		if( bLead && !bRealShort )
		{
		    ClockDisp.szDate[j++] = (pDate->year < 2000 ? '1' : '2');
		    ClockDisp.szDate[j++] = (pDate->year < 2000 ? '9' : '0');
		}
		if( !bRealShort )
		{
		    ClockDisp.szDate[j++] = '0' + (pDate->year % 100) / 10;
		    ClockDisp.szDate[j++] = '0' + (pDate->year % 100) % 10;
		}
	    break;

	    default:
		/* copy the current character into the formatted string - it
		 * is a separator. BUT: don't copy a separator into the
		 * very first position (could happen if the year comes first,
		 * but we're not using the year)
		 */
		if( j )
		    ClockDisp.szDate[j++] = cSep;
	    break;
	}
    }
    while( (ClockDisp.szDate[j-1] < '0') || (ClockDisp.szDate[j-1] > '9') )
	j--;
    ClockDisp.szDate[j] = 0;
    ClockDisp.nDateLen = j;
}


/*
 * FormatTimeStr()
 *
 * Creates a template for the time, based on options in the ClockDisp
 * structure. ie: seconds or no seconds, AM/PM string, etc.
 * The result is used in ExtTextOut calls to determine the size of the
 * time string.
 * Note that this is based on the assumption that digits are fixed pitch
 * (and so '8' is used as a dummy digit).
 * Bad things will happen if the selected font has proportional digits!!!
 */

void NEAR PASCAL FormatTimeStr()
{
PSTR	pstr;
int	i;

    pstr = ClockDisp.szTimeFmt;
    wsprintf( (LPSTR)pstr, (LPSTR)"88%c88", ClockDisp.cTimeSep );
    if( !ClockDisp.bIconic )
    {
	/* print seconds (unless disabled) and AM/PM too */
	if( !ClockDisp.bNoSeconds )
	    wsprintf( (LPSTR)pstr+5, (LPSTR)"%c88", ClockDisp.cTimeSep );

	lstrcat( pstr, " " );
	i = ( lstrlen(ClockDisp.szAMPM[0]) > lstrlen(ClockDisp.szAMPM[1]) ?
	    lstrlen(ClockDisp.szAMPM[0]) : lstrlen(ClockDisp.szAMPM[1]) );
	for( ; i > 0; i-- )
	    /* build the widest possible string with the specified number
	     * of characters. Assumes the widest proportional char. is M
	     */
	    lstrcat( pstr, "M" );

    }
    ClockDisp.nTimeLen = lstrlen( pstr );
    if( pstr[ ClockDisp.nTimeLen-1 ] == ' ' )
    {
	ClockDisp.nTimeLen--;
	pstr[ ClockDisp.nTimeLen ] = 0;
    }
}




/*
 * SizeFont() - size font according to window size
 *
 * Only useful in digital mode.
 * Create a font that will fit the current time format (based on the
 * time template). Center the string, set up the positions for the
 * different components of the time string.
 * Do the same for the date, unless that option is disabled.
 * 2 results:
 *  fonts are created. The font handles are stored in global variables
 *  string is positioned. Results are stored in the ClockDisp structure
 *    (ie: starting positions and extents)
 */

void NEAR PASCAL SizeFont(HWND hWnd, int newHeight, int newWidth )
{
register HDC    hDC;
DWORD	   dwTimeExt;
DWORD	   dwDateExt;
OUTLINETEXTMETRIC otmStruc;
int	   nzExts[ 15 ];
int	   nOldFit, nFit;
int	   nAMPMIndx = 0;
int	   DesiredWidth;
int	   DesiredHeight;
int	   InitialHeight;
HCURSOR    hOldCur;
HFONT h;

    if (ClockDisp.wFormat == IDM_DIGITAL)
        {
	hOldCur = SetCursor( hCurWait );

	hDC = GetDC(hWnd);
        if (hFont != NULL)
            DeleteObject(hFont);

	if (ClockDisp.bIconic)  /* Adjust for fat border */
          {
	    newWidth -= 4;
	    newHeight -= 4;
          }

	/* use up 7/8 of the x-extent of the window */
	DesiredWidth = (newWidth * 7) / 8;

	if( bDisplayDate )
	    /* display the date with the time - time only occupied a third
	     * of the screen height
	     */
	    DesiredHeight = 3 * newHeight / 8;
	else
	    /* no date - time occupies two-thirds the screen height */
	    DesiredHeight = 7 * newHeight / 8;

        if (DesiredHeight < MINDESIREDHEIGHT)
            DesiredHeight = MINDESIREDHEIGHT;

	if (ClockDisp.bIconic)  /* Readjust for fat border */
          {
	    newWidth += 4;
	    newHeight += 4;
          }

	/* create initial font real big, for more precision in calculations.
	 * This will give us an extent for out string, we can then figure
	 * out the correct font height to fit the string (using a ratio).
	 */
	InitialHeight = 1000;

	FontStruct.lfWidth = 0; 		/* don't stretch fonts */
	FontStruct.lfHeight = -InitialHeight;

#ifdef DBCS
	/* In Win 3.0 if the following were not done some unexpected font
	 * maybe selected in special cases.  Especially in Japan with
	 * vertical writing.
	 */
	FontStruct.lfEscapement  = 0;
	FontStruct.lfOrientation = 0;
#endif
	hFont = CreateFontIndirect(&FontStruct);
	if( hFont )
	    h = SelectObject(hDC, hFont);
	else
	    h = 0;

	dwTimeExt = GetTextExtent( hDC, ClockDisp.szTimeFmt, ClockDisp.nTimeLen );
	if( bDisplayDate )
	    dwDateExt = GetTextExtent( hDC, ClockDisp.szDate, ClockDisp.nDateLen );

	if( h )
	    SelectObject(hDC, h);

	/* compute appropriate font for time string:
	 * establish a ratio current size to required size.
	 * This may yield a font too tall to fit the window, so limit
	 * the font height.
	 */
	FontStruct.lfHeight = -MulDiv( InitialHeight, DesiredWidth,
		LOWORD( dwTimeExt ) );
	if( FontStruct.lfHeight < -DesiredHeight )
	    FontStruct.lfHeight = -DesiredHeight;
	else if ( FontStruct.lfHeight > -MINDESIREDHEIGHT )
	    FontStruct.lfHeight = -MINDESIREDHEIGHT;

	for(nOldFit = 0, nFit = -1; FontStruct.lfHeight <= -MINDESIREDHEIGHT; )
	{
	    nOldFit = nFit;

	    /* little loop to take care of round-off errors, which may
	     * cause our initial "guess" to be slightly too large. So
	     * check that the string fits (in most cases it will),
	     * otherwise, re-create the font in a slightly smaller size.
	     */
	    if( hFont )
		DeleteObject( hFont );
	    hFont = CreateFontIndirect(&FontStruct);

	    if( hFont )
		h = SelectObject(hDC, hFont);
	    else
		h = 0;

	/* The GetTextExtentEx API was ripped out before 3.1 shipped and
	 * this code depended on it.  I guarantee this is no slower than
	 * the original!		30 January 91	[rayen]
	 */
	    {
		int i;
		DWORD OLDdwTimeExt = 0;

		nFit = 0;
		for (i=1; i <= ClockDisp.nTimeLen; i++) {
			dwTimeExt = GetTextExtent(hDC, ClockDisp.szTimeFmt, i);
			if (LOWORD(dwTimeExt) > DesiredWidth) {
				dwTimeExt = OLDdwTimeExt;
				break;
			}
			else {
				nzExts[i-1] = LOWORD(dwTimeExt);
				OLDdwTimeExt = dwTimeExt;
				nFit++;
			}
		}
	    }

	    if( h )
		SelectObject(hDC, h);

	    if( nFit == ClockDisp.nTimeLen ) /* if string fits, exit loop */
	break;

	    FontStruct.lfHeight += 2;	    /* remember height is negative! */
	}

	/* compute placement and extents */
	ClockDisp.nSizeChar = nzExts[0];
	ClockDisp.nSizeSep = nzExts[2] - nzExts[1];
	ClockDisp.nPosHr = (newWidth - LOWORD( dwTimeExt )) / 2;
	ClockDisp.nPosSep1 = ClockDisp.nPosHr + nzExts[ 1 ];
	ClockDisp.nPosMin = ClockDisp.nPosHr + nzExts[2];
	if( !ClockDisp.bIconic )
	{
	    if( !ClockDisp.bNoSeconds )
	    {
		ClockDisp.nPosSep2 = ClockDisp.nPosHr + nzExts[4];
		ClockDisp.nPosSec = ClockDisp.nPosHr + nzExts[5];
		if( ClockDisp.nTimeLen > 8 )
		    nAMPMIndx = 8;
	    } else if( ClockDisp.nTimeLen > 5 )
		nAMPMIndx = 5;
	    if( nAMPMIndx ) {
		ClockDisp.nPosAMPM = ClockDisp.nPosHr + nzExts[nAMPMIndx];
		ClockDisp.nSizeAMPM = LOWORD( dwTimeExt ) - nzExts[nAMPMIndx];
	    } else {
		ClockDisp.nPosAMPM = 0;
		ClockDisp.nSizeAMPM = 0;
	    }
	}

	ClockDisp.nSizeY  = HIWORD( dwTimeExt );

	/* compute size of shadow offset - if the font is too small, no
	 * shadow (offset = 0)
	 */
	ClockDisp.wShdwOff =
	    ( ( ClockDisp.nSizeChar + ClockDisp.nSizeY ) < 90 ) ?
	    0 : 2 * GetSystemMetrics( SM_CXBORDER );

	/* allocate a bitmap for 2 digits */
	if( ClockDisp.hBitmap != NULL )
	    DeleteObject( ClockDisp.hBitmap );
	ClockDisp.hBitmap = CreateDiscardableBitmap( hDC,
	    2*ClockDisp.nSizeChar + 2*ClockDisp.wShdwOff, ClockDisp.nSizeY );

	/* prepare a font for the date */
	if( bDisplayDate )
	{
	    DesiredHeight = -(FontStruct.lfHeight * 3) / 4;
            if (DesiredHeight < 2)
                DesiredHeight = 2;

	    /* compute appropriate font for date - same algorithm as time */
	    FontStruct.lfHeight = -MulDiv( InitialHeight, DesiredWidth,
		LOWORD( dwDateExt ) );
	    if (-FontStruct.lfHeight > DesiredHeight )
		FontStruct.lfHeight = -DesiredHeight;
	    if (FontStruct.lfHeight > -2)
		FontStruct.lfHeight = -2;

	    while (FontStruct.lfHeight < 0)
	    {
		if (hFontDate != NULL)
		    DeleteObject(hFontDate);
		hFontDate = CreateFontIndirect(&FontStruct);

		if( hFontDate )
		    h = SelectObject(hDC, hFontDate);
		else
		    h = 0;
		dwDateExt = GetTextExtent( hDC, ClockDisp.szDate,
		    ClockDisp.nDateLen );
		if( h )
		    SelectObject(hDC, h );
		if( LOWORD( dwDateExt ) < DesiredWidth )
	    break;
		FontStruct.lfHeight += 2;

	    }

	    /* compute date placement and extents */
	    ClockDisp.nPosDateX = (newWidth - LOWORD( dwDateExt )) / 2;
	    ClockDisp.nSizeDateX = LOWORD( dwDateExt );
	    ClockDisp.nSizeDateY = HIWORD( dwDateExt );

	    ClockDisp.nPosY = (newHeight - (ClockDisp.nSizeY +
		ClockDisp.nSizeDateY)) / 2;
	    ClockDisp.nPosDateY = ClockDisp.nPosY + ClockDisp.nSizeY;

	} else {
	    /* no date, so center the time */
	    ClockDisp.nPosY = (newHeight - ClockDisp.nSizeY) / 2;
	}
	ReleaseDC(hWnd, hDC);

	SetCursor( hOldCur );
    }

}


/*
 *  CompClockDim() - Recompute the clock's dimensions.
 */

void NEAR PASCAL CompClockDim(void)

{
int        i;
register int    tWidth;
register int    tHeight;

    tWidth = clockRect.right - clockRect.left;
    tHeight = clockRect.bottom - clockRect.top;

    if( tWidth > MulDiv(tHeight,aspectD,aspectN) )
        {
	i = MulDiv( tHeight, aspectD, aspectN );
        clockRect.left += (tWidth - i) >> 1;
        clockRect.right = clockRect.left + i;
        }
    else
        {
	i = MulDiv( tWidth, aspectN, aspectD );
        clockRect.top += (tHeight - i) >> 1;
        clockRect.bottom = clockRect.top + i;
        }
}


/*
 *  ClockTimerInterval()
 *
 *  Sets the timer interval. Two things affect this interval:
 *    1) if the window is iconic, or
 *    2) if Seconds option has been disabled
 *  In both cases, timer ticks occur every half-minute. Otherwise, timer
 *  every half-second.
 *  Gets the flags from ClockDisp structure.
 */

void NEAR PASCAL ClockTimerInterval( HWND hWnd )
{
    if( ClockDisp.bIconic || ClockDisp.bNoSeconds )
    {
	/* Update once every 1/2 minute in the iconic state, or if
	 * seconds display suppressed
	 */
        KillTimer(hWnd, TimerID);
	SetTimer(hWnd, TimerID, (WORD)ICON_TLEN, 0L);
    } else {
        /* Update every 1/2 second in the opened state. */
        KillTimer(hWnd, TimerID);
	SetTimer(hWnd, TimerID, OPEN_TLEN, 0L);
    }
}

/*
 *  ResetWinTitle() - Sets the window title with the date if appropriate
 *
 *  The date is part of the window text when the clock is minimized, or when
 *  it is analog, and the date option is selected.
 */

void NEAR PASCAL ResetWinTitle( HWND hWnd )
{
char	szNewTitle[BUFLEN+20];

    if( ((ClockDisp.wFormat == IDM_DIGITAL) && !ClockDisp.bIconic)
	|| ClockDisp.bNoDate )
	SetWindowText( hWnd, szAppName );   /* no date in title if digital */
    else
    {
	wsprintf( szNewTitle, "%s - %s", (LPSTR)szAppName, (LPSTR)ClockDisp.szDate );
	SetWindowText( hWnd, szNewTitle );
    }
}



/*
 *  ClockSize()
 */

void NEAR PASCAL ClockSize(register HWND hWnd,
			   int		 newWidth,
			   int		 newHeight,
			   WORD 	 SizeWord)
{
char	szNewTitle[ 80 ];
BOOL	bChanged = FALSE;

    SetRect( &clockRect, 0, 0, newWidth, newHeight);
    CompClockDim();

    if (SizeWord == SIZEICONIC)
    {
	ClockDisp.bIconic = TRUE;
	bChanged = TRUE;
    }
    else if (ClockDisp.bIconic)
    {
	ClockDisp.bIconic = FALSE;
	bChanged = TRUE;
    }

    if( bChanged )
    {
	ClockTimerInterval( hWnd );
	FormatTimeStr();
	if( !ClockDisp.bNoDate )
	{
	    FormatDateStr( &oDate, ClockDisp.bIconic );
	    ResetWinTitle( hWnd );    /* date has changed */
	}
    }
}


/*
 *  DrawIconBorder() - Draws a Border around either icon-clock.
 */

void NEAR PASCAL DrawIconBorder(HWND hWnd, register HDC hDC)
{
RECT Rect;

    /* draws a "sunk-in" border, ie: double black outline top and left,
     * single white outline bottom and right.
     */
    GetClientRect( hWnd, &Rect );

    SelectObject( hDC, GetStockObject( BLACK_PEN ) );
    MoveTo( hDC, Rect.left, Rect.top + 1 );
    LineTo( hDC, Rect.left, Rect.bottom - 1 );
    MoveTo( hDC, Rect.left+1, Rect.bottom - 1 );
    LineTo( hDC, Rect.right - 1, Rect.bottom - 1 );
    MoveTo( hDC, Rect.right - 1, Rect.bottom - 2 );
    LineTo( hDC, Rect.right - 1, Rect.top );
    MoveTo( hDC, Rect.right - 2, Rect.top );
    LineTo( hDC, Rect.left, Rect.top );

    MoveTo( hDC, Rect.left + 2, Rect.top + 2 );
    LineTo( hDC, Rect.left + 2, Rect.bottom - 3 );
    LineTo( hDC, Rect.right - 3, Rect.bottom - 3 );
    LineTo( hDC, Rect.right - 3, Rect.top + 2 );
    LineTo( hDC, Rect.left + 2, Rect.top + 2 );

    SelectObject( hDC, hpenRed );
    MoveTo( hDC, Rect.left + 1, Rect.top + 1 );
    LineTo( hDC, Rect.left + 1, Rect.bottom - 2 );
    LineTo( hDC, Rect.right - 2, Rect.bottom - 2 );
    LineTo( hDC, Rect.right - 2, Rect.top + 1 );
    LineTo( hDC, Rect.left + 1, Rect.top + 1 );
}


/*
 *  DrawFace()
 */

void NEAR PASCAL DrawFace(HDC hDC)
{
int        i;
RECT        tRect;
LPPOINT   ppt;
int        blobHeight, blobWidth;
int	   clockHeight, clockWidth;
DWORD	  rgbCol;

    blobWidth = MulDiv( MAXBLOBWIDTH, (clockRect.right - clockRect.left), HorzRes );
    blobHeight = MulDiv( blobWidth, aspectN, aspectD );

    if (blobHeight < 2)
        blobHeight = 1;

    if (blobWidth < 2)
        blobWidth = 2;

    InflateRect( &clockRect, -(blobHeight >> 1), -(blobWidth >> 1));

    clockRadius = (clockRect.right - clockRect.left-8) >> 1;
    clockCenter.y = clockRect.top + ((clockRect.bottom - clockRect.top) >> 1) - 1;
    clockCenter.x = clockRect.left + clockRadius+3;

    for (i=0; i < 60; i++)
        {
        ppt = lpcirTab + i;

	tRect.top  = MulDiv( ppt->y, clockRadius, 8000 ) + clockCenter.y;
	tRect.left = MulDiv( ppt->x, clockRadius, 8000 ) + clockCenter.x;

        if (i % 5)
            {
            /* Draw a dot. */
            if (blobWidth > 2 && blobHeight >= 2)
		{
		tRect.right = tRect.left + 2;
		tRect.bottom = tRect.top + 2;
		FillRect( hDC, &tRect, GetStockObject( WHITE_BRUSH ) );
		OffsetRect( &tRect, -1, -1 );
		FillRect( hDC, &tRect, hbrForeground );
		tRect.left++;
		tRect.top++;
		FillRect(hDC, &tRect, hbrColorWindow);
                }
            }
	else if( !ClockDisp.bIconic )
            {
            tRect.right = tRect.left + blobWidth;
            tRect.bottom = tRect.top + blobHeight;
	    OffsetRect( &tRect, -(blobWidth >> 1) , -(blobHeight >> 1));

	    SelectObject( hDC, GetStockObject( BLACK_PEN ) );
	    SelectObject( hDC, hbrBlobColor );

	    Rectangle(hDC, tRect.left, tRect.top, tRect.right, tRect.bottom );
	    SelectObject( hDC, hpenBlobHlt );
	    MoveTo( hDC, tRect.left, tRect.bottom-1 );
	    LineTo( hDC, tRect.left, tRect.top );
	    LineTo( hDC, tRect.right-1, tRect.top );
	    }
	else
	    {
	    PatBlt( hDC, tRect.left, tRect.top, 2, 2, BLACKNESS );
	    PatBlt( hDC, tRect.left, tRect.top, 1, 1, WHITENESS );
	    }
        }
    InflateRect( &clockRect, (blobHeight >> 1), (blobWidth >> 1));
}


/*
 *  DrawHand() - Draw the second hand using XOR mode.
 */

void NEAR PASCAL DrawHand(register HDC hDC,
			  int	       pos,
			  HPEN	       hPen,
			  int	       scale,
			  int	       patMode)
{
LPPOINT   lppt;
int       radius;

    MoveTo(hDC, clockCenter.x, clockCenter.y);
    radius = MulDiv( clockRadius, scale, 100 );
    lppt = lpcirTab+pos;
    SetROP2(hDC, patMode);
    SelectObject(hDC, hPen);

    LineTo(hDC, clockCenter.x + MulDiv( lppt->x, radius, 8000 ),
	clockCenter.y + MulDiv( lppt->y, radius, 8000 ) );
}


/*
 *  DrawFatHand() - Draws either hour or minute hand.
 */

void NEAR PASCAL DrawFatHand(register HDC hDC, int pos, HPEN hPen, BOOL hHand)
{
register int    m;
int        n;
int        scale;
int        radius;
POINT     *pt;
POINT     tip;
POINT     stip;

    SetROP2(hDC, 13);

    SelectObject(hDC, hPen);

    scale = hHand ? 7 : 5;

    n = (pos+15)%60;
    m = MulDiv( clockRadius, scale, 100 );
    stip.y = MulDiv( lpcirTab[n].y, m, 8000 );
    stip.x = MulDiv( lpcirTab[n].x, m, 8000 );

    scale = hHand ? 65 : 80;
    tip.y = MulDiv( lpcirTab[pos].y, MulDiv( clockRadius, scale, 100 ), 8000 );
    tip.x = MulDiv( lpcirTab[pos].x, MulDiv( clockRadius, scale, 100 ), 8000 );

    MoveTo(hDC, clockCenter.x+stip.x, clockCenter.y+stip.y);
    LineTo(hDC, clockCenter.x+tip.x,  clockCenter.y+tip.y);
    MoveTo(hDC, clockCenter.x-stip.x, clockCenter.y-stip.y);
    LineTo(hDC, clockCenter.x+tip.x,  clockCenter.y+tip.y);

    scale = hHand ? 15 : 20;

    n = (pos + 30) % 60;
    m = MulDiv( clockRadius, scale, 100 );
    tip.y = MulDiv( lpcirTab[n].y, m, 8000 );
    tip.x = MulDiv( lpcirTab[n].x, m, 8000 );
    MoveTo(hDC, clockCenter.x+stip.x, clockCenter.y+stip.y);
    LineTo(hDC, clockCenter.x+tip.x,  clockCenter.y+tip.y);
    MoveTo(hDC, clockCenter.x-stip.x, clockCenter.y-stip.y);
    LineTo(hDC, clockCenter.x+tip.x,  clockCenter.y+tip.y);
}


/*
 *  PrintShadowText()
 *
 *  Parameters:
 *	HDC hdc - the window DC
 *	int nx, ny, sizex, sizey - position and extent of bounding box
 *	PSTR pszStr - actual string to print
 *	int nStrLen - length of pszStr
 *	HDC hOffScrnDC - an offscreen DC used to paint the shadowed text.
 *			 If this is NULL, the text is not shadowed.
 *			 Assumes the bitmap associated with this DC can
 *			 contain 2 digits. If the specified bounding box
 *			 does not fit in the bitmap, the shadowed text is
 *			 painted directly to the window DC (may cause flashing)
 *
 *  Shadowed text is: a white highlight top and left, dark highlight bottom
 *  and right. The character itself is painted the same color as the background
 *  (so only noticeable if both highlights are noticeable).
 */

void NEAR PASCAL PrintShadowText( register HDC hDC, int nx, int ny, int sizex,
    int sizey, PSTR pszStr, int nStrLen, HDC hOffScrnDC )
{
    RECT    Rect;
    register WORD    Shadow;

    if( !hOffScrnDC || fNoShadow)
    {
	/* If no valid offscreen DC is provided, then we can NOT print
	 * shadowed text. Simply print the normal font.
	 */
	SetTextColor(hDC, GetSysColor( COLOR_BTNTEXT ));

	Rect.top = ny;
	Rect.bottom = ny + sizey;
	Rect.left = nx;
	Rect.right = nx + sizex;
	ExtTextOut( hDC, nx, ny, ETO_OPAQUE | ETO_CLIPPED, &Rect,
	    pszStr, nStrLen, NULL );

    } else if( sizex > 2*ClockDisp.nSizeChar )
    {
	/* print the shadowed text (but don't use offscreen bitmap because
	 * the string is too long to fit)
	 */
	Shadow = ClockDisp.wShdwOff;
	SetTextColor(hDC, GetSysColor( COLOR_BTNHIGHLIGHT ));

	Rect.top = ny - Shadow;
	Rect.bottom = ny + sizey + Shadow;
	Rect.left = nx - Shadow;
	Rect.right = nx + sizex + Shadow;

	ExtTextOut(hDC, nx - Shadow, ny - Shadow,
	  ETO_OPAQUE | ETO_CLIPPED, &Rect, pszStr, nStrLen, NULL);

	SetBkMode( hDC, TRANSPARENT );
	SetTextColor(hDC, GetSysColor( COLOR_BTNSHADOW ));
	ExtTextOut(hDC, nx + Shadow, ny + Shadow,
	  ETO_CLIPPED, &Rect, pszStr, nStrLen, NULL);

	SetTextColor(hDC, GetSysColor( COLOR_BTNFACE ) );
	ExtTextOut( hDC, nx, ny, ETO_CLIPPED, &Rect, pszStr, nStrLen, NULL );

    } else {
	/* use the off-screen bitmap, and print shadowed text. */
	Shadow = ClockDisp.wShdwOff;

	Rect.left = 0;
	Rect.right = sizex + 2* Shadow;
	Rect.top = 0;
	Rect.bottom = sizey + 2* Shadow;

	SetTextColor(hOffScrnDC, GetSysColor( COLOR_BTNHIGHLIGHT ));
	ExtTextOut( hOffScrnDC, 0, 0, ETO_OPAQUE | ETO_CLIPPED, &Rect, pszStr,
	    nStrLen, NULL );
	SetBkMode( hOffScrnDC, TRANSPARENT );
	SetTextColor(hOffScrnDC, GetSysColor( COLOR_BTNSHADOW ));
	ExtTextOut(hOffScrnDC, 2 * Shadow, 2* Shadow,
	  ETO_CLIPPED, &Rect, pszStr, nStrLen, NULL);

	SetTextColor(hOffScrnDC, GetSysColor( COLOR_BTNFACE ) );
	ExtTextOut( hOffScrnDC, Shadow, Shadow,
	    ETO_CLIPPED, &Rect, pszStr, nStrLen, NULL );

	BitBlt( hDC, nx-Shadow, ny-Shadow,
	    Rect.right, Rect.bottom, hOffScrnDC, 0, 0, SRCCOPY );
    }

}


/*
 *  ClockPaint()
 */

void NEAR PASCAL ClockPaint(HWND hWnd, register HDC hDC, int hint)
{
int     hour;
char    *pcSrc;
char    *pcDest;
RECT    Rect;
TIME	nTime;
DATE	nDate;
char	szTime[ 6 ];
HDC	hTmpDC = NULL;
HBITMAP hOldBM;
HFONT	h;

    GetTime(&nTime);
    ConvTime(&nTime);
    GetDate(&nDate);
    if( nDate.day != oDate.day )
    {
	/* new date - so reformat date string */
	FormatDateStr( &nDate, ClockDisp.bIconic );
	ResetWinTitle( hWnd );
	bNewFont = TRUE;
    }

    if (ClockDisp.wFormat == IDM_DIGITAL)
    {
	/*******************/
	/* Digital Display */
	/*******************/

        /* Is the font ready yet? */
	if (!hFont || bNewFont)
	{
            /* Create a suitable font */
	    GetClientRect(hWnd, &Rect);
	    SizeFont(hWnd, Rect.bottom - Rect.top, Rect.right - Rect.left );
	    bNewFont = FALSE;
	}

	if( hFont )
	    h = SelectObject( hDC, hFont );
	else
	    h = 0;
	SetBkColor(hDC, GetSysColor( COLOR_BTNFACE ));
	SetTextAlign(hDC, TA_LEFT);

	if( ClockDisp.wShdwOff && ( hTmpDC = CreateCompatibleDC( hDC ) ))
	{
	    /* we will want to print shadowed text. Attempt to allocate
	     * the offscreen DC and bitmap for this.
	     */
	    if(!ClockDisp.hBitmap ||
               !(hOldBM = SelectObject( hTmpDC, ClockDisp.hBitmap )) )
	    {
		/* select failed. Perhaps the bitmap was discarded.
		 * So attempt to reallocate a bitmap
		 */
		if( ClockDisp.hBitmap )
		    DeleteObject( ClockDisp.hBitmap );
		ClockDisp.hBitmap = CreateDiscardableBitmap( hDC,
		    2*ClockDisp.nSizeChar + 2*ClockDisp.wShdwOff,
		    ClockDisp.nSizeY );
		if( !ClockDisp.hBitmap ||
		    !(hOldBM = SelectObject( hTmpDC, ClockDisp.hBitmap )) )
		{
		    /* either we couldn't re-allocate the bitmap, or the
		     * select failed again (ie: not because the bitmap
		     * was discarded). Either way, we can't use an offscreen.
		     */
		    DeleteDC( hTmpDC );
		    hTmpDC = NULL;
		}
	    }
	    if( hTmpDC )
	    {
		/* we can use our offscreen. Prepare it for use.
		 */
		if( hFont )
		    SelectObject( hTmpDC, hFont );
		SetBkColor(hTmpDC, GetSysColor( COLOR_BTNFACE ));
		SetTextAlign(hTmpDC, TA_LEFT);
	    }
	}


	if (hint == REPAINT || ClockDisp.bIconic)
	{
	    SelectObject(hDC, hbrColorWindow );
            /* Set old values as undefined, so entire clock updated. */
            oTime.hour24 = 25;
            oTime.minute = 60;
	    oTime.ampm	 = 2;
	    oDate.day = 0;

	    /* paint the separators */
	    PrintShadowText( hDC, ClockDisp.nPosSep1, ClockDisp.nPosY,
		ClockDisp.nSizeSep, ClockDisp.nSizeY, &ClockDisp.cTimeSep, 1,
		hTmpDC );
	    if( !ClockDisp.bIconic && !ClockDisp.bNoSeconds )
		PrintShadowText( hDC, ClockDisp.nPosSep2, ClockDisp.nPosY,
		    ClockDisp.nSizeSep, ClockDisp.nSizeY, &ClockDisp.cTimeSep, 1,
		    hTmpDC );

	}

	/* paint the am/pm text (or "GMT"-type strings) */
	if( (oTime.ampm != nTime.ampm) && !ClockDisp.bIconic )
	    PrintShadowText( hDC, ClockDisp.nPosAMPM, ClockDisp.nPosY,
		ClockDisp.nSizeAMPM, ClockDisp.nSizeY,
		ClockDisp.szAMPM[nTime.ampm], lstrlen( ClockDisp.szAMPM[nTime.ampm] ),
		hTmpDC );

	if( !ClockDisp.bIconic && !ClockDisp.bNoSeconds )
	{
	    /* paint the seconds */
	    szTime[0] = '0' + nTime.second / 10;
	    szTime[1] = '0' + nTime.second % 10;
	    PrintShadowText( hDC, ClockDisp.nPosSec, ClockDisp.nPosY,
		2*ClockDisp.nSizeChar, ClockDisp.nSizeY, szTime, 2, hTmpDC );
	}

	if (oTime.minute != nTime.minute)
	{
	    /* paint the minutes */
	    szTime[0]  = '0' + nTime.minute / 10;
	    szTime[1]  = '0' + nTime.minute % 10;
	    PrintShadowText( hDC, ClockDisp.nPosMin, ClockDisp.nPosY,
		2*ClockDisp.nSizeChar, ClockDisp.nSizeY, szTime, 2, hTmpDC );
	}

	if (oTime.hour24 != nTime.hour24)
	{
	    /* paint the hours */
            if (ClockDisp.wTimeFormat)
                hour = nTime.hour24;
	    else
		hour = nTime.hour12;

	    szTime[0] = '0' + hour / 10;
	    szTime[1] = '0' + hour % 10;
	    /* Kill Leading zero if needed. */
	    if (nLeadZero == 0 && szTime[0] == '0')
	    {
		PrintShadowText( hDC, ClockDisp.nPosHr + ClockDisp.nSizeChar,
		    ClockDisp.nPosY, ClockDisp.nSizeChar, ClockDisp.nSizeY,
		    szTime+1, 1, hTmpDC );
		if( (hour == 1) || (hour == 0) )
		{
		    /* if we just switched from 12 to 1 (or 11 to 0),
		     * erase leading 1
		     */
		    Rect.left = ClockDisp.nPosHr;
		    Rect.top = ClockDisp.nPosY;
		    Rect.right = ClockDisp.nPosHr + ClockDisp.nSizeChar;
		    Rect.bottom = ClockDisp.nPosY + ClockDisp.nSizeY;
		    FillRect( hDC, &Rect, hbrColorWindow );
		}
	    } else
		PrintShadowText( hDC, ClockDisp.nPosHr, ClockDisp.nPosY,
		    2*ClockDisp.nSizeChar, ClockDisp.nSizeY, szTime, 2, hTmpDC );
	}

	if( hTmpDC )
	{
	    SelectObject( hDC, hOldBM );
	    DeleteDC( hTmpDC );
	    hTmpDC = NULL;
	}

	if( (oDate.day != nDate.day) && bDisplayDate )
	{
	    /* paint the date - first erase old string, 'cause new string
	     * may be shorter. Problem: we no longer know the extent of
	     * the old string, so paint the whole x-extent of the clock
	     * window. Don't worry, this doesn't happen too often. */
	    GetClientRect( hWnd, &Rect );
	    Rect.top = ClockDisp.nPosDateY;
	    Rect.bottom = ClockDisp.nPosDateY + ClockDisp.nSizeDateY;
	    FillRect( hDC, &Rect, hbrColorWindow );

	    if( hFontDate )
		h = SelectObject( hDC, hFontDate );
	    else
		h = 0;
	    PrintShadowText( hDC, ClockDisp.nPosDateX, ClockDisp.nPosDateY,
		ClockDisp.nSizeDateX, ClockDisp.nSizeDateY,
		ClockDisp.szDate, ClockDisp.nDateLen, hTmpDC );
	}

	if( h )
	    SelectObject(hDC, h );

    } else {
	/******************/
        /* Analog display */
	/******************/

        lpcirTab = (LPPOINT)GlobalLock(hcirTab);

        if (hint == REPAINT)
	    {
            SetBkMode(hDC, TRANSPARENT);

	    DrawFace(hDC);
	    if( !ClockDisp.bIconic )
	    {
		DrawFatHand(hDC, oTime.hour * 5 + (oTime.minute / 12), hpenForeground, HHAND);
		DrawFatHand(hDC, oTime.minute, hpenForeground, MHAND);
	    } else {
		DrawHand( hDC, oTime.hour * 5 + (oTime.minute / 12), hpenForeground, HOURSCALE, R2_COPYPEN );
		DrawHand( hDC, oTime.minute, hpenForeground, MINUTESCALE, R2_COPYPEN );
	    }

	    if( !ClockDisp.bIconic && !ClockDisp.bNoSeconds )
		/* Draw the second hand. */
                DrawHand(hDC, oTime.second, hpenBackground, SECONDSCALE, R2_NOT);

            /* NOTE: Don't update oTime in this case! */

	    GlobalUnlock(hcirTab);
	    if( ClockDisp.bIconic )
		DrawIconBorder( hWnd, hDC );
	    return;
            }
	else if (hint == HANDPAINT)
        {
	    SetBkMode(hDC, TRANSPARENT);
	    if ((!ClockDisp.bIconic && !ClockDisp.bNoSeconds) && nTime.second != oTime.second)
		/* Erase the old second hand. */
		DrawHand(hDC, oTime.second, hpenBackground, SECONDSCALE, R2_NOT);

	    if (nTime.minute != oTime.minute || nTime.hour != oTime.hour)
	    {
		if (ClockDisp.bIconic)
		{
		    DrawHand(hDC, oTime.minute, hpenBackground, MINUTESCALE, R2_COPYPEN);
		    DrawHand(hDC, oTime.hour * 5 + (oTime.minute / 12), hpenBackground, HOURSCALE, R2_COPYPEN);
		    DrawHand(hDC, nTime.minute, hpenForeground, MINUTESCALE, R2_COPYPEN);
		    DrawHand(hDC, nTime.hour * 5 + (nTime.minute / 12), hpenForeground, HOURSCALE, R2_COPYPEN);
		} else {
		    DrawFatHand(hDC, oTime.minute, hpenBackground, MHAND);
		    DrawFatHand(hDC, oTime.hour*5+(oTime.minute/12), hpenBackground, HHAND);
		    DrawFatHand(hDC, nTime.minute, hpenForeground, MHAND);
		    DrawFatHand(hDC, (nTime.hour) * 5 + (nTime.minute / 12), hpenForeground, HHAND );
                }
            }

	    if ((!ClockDisp.bIconic && !ClockDisp.bNoSeconds) && nTime.second != oTime.second)
		/* Draw new second hand */
		DrawHand(hDC, nTime.second, hpenBackground, SECONDSCALE, R2_NOT);
	}
    GlobalUnlock(hcirTab);
    }

    if( ClockDisp.bIconic )
	DrawIconBorder( hWnd, hDC );

    oTime = nTime;
    oDate = nDate;
}


/*
 *  ClockTimer() 
 *
 *	msg - timer ID
 *
 * Called by windows to tell CLOCK there has been a time change.
 *
 */

void NEAR PASCAL ClockTimer(HWND hWnd, WORD msg)
{
HDC    hDC;
TIME	nTime;
DATE	nDate;

    GetTime(&nTime);
    GetDate(&nDate);

    if (ClockDisp.bNoSeconds || ClockDisp.bIconic)
      {
        KillTimer(hWnd, TimerID);
	SetTimer(hWnd, TimerID, (WORD)(61 - nTime.second) * 100, 0L);
      }
    /* It's possible to change any part of the system at any time
     * through the Control Panel.  So we check everything.
     */     
    if (((nTime.second == oTime.second) || ClockDisp.bIconic || ClockDisp.bNoSeconds) &&
        (nTime.minute == oTime.minute)          &&
	(nTime.hour24 == oTime.hour24)		&&
	((nDate.day == oDate.day) || ClockDisp.bNoDate) )
        return;

    hDC = GetDC(hWnd);
    ClockPaint(hWnd, hDC, HANDPAINT);
    ReleaseDC(hWnd, hDC);
}


/*
 *  ClockCreate()
 */

void NEAR PASCAL ClockCreate(HWND hWnd)
{
int        i;
register HDC    hDC;
int        HorzSize;
int        VertSize;
LPPOINT    lppt;

    hDC = GetDC(hWnd);
    VertRes = GetDeviceCaps(hDC, VERTRES);
    HorzRes = GetDeviceCaps(hDC, HORZRES);
    VertSize= GetDeviceCaps(hDC, VERTSIZE);
    HorzSize= GetDeviceCaps(hDC, HORZSIZE);
    ReleaseDC(hWnd, hDC);

    aspectN = MulDiv(VertRes, 100, VertSize);
    aspectD = MulDiv(HorzRes, 100, HorzSize);

    CreateTools();

    /* Scale cosines for aspect ratio if this is the first instance */
    if (bFirst)
        {
        /* Only lock data into space for first instance. */

        lpcirTab = (LPPOINT)GlobalLock(hcirTab);
        for (i=0; i < 60; i++)
            {
            lppt = lpcirTab+i;
	    lppt->y = MulDiv( lppt->y, aspectN, aspectD );
            }
        GlobalUnlock(hcirTab);
    }
}



/*
 *  FormatInit() -  International initialization.
 */

void NEAR PASCAL FormatInit(register HANDLE hInstance, BOOL fModeChange)
{
WORD i, ii;
char szWinHeader[21], szKeyName[21], szRetVal[21];


    LoadString(hInstance, IDS_INTL, szWinHeader, 20);

    LoadString(hInstance, IDS_ITIME, szKeyName, 20);
    ClockDisp.wTimeFormat = GetProfileInt( szWinHeader, szKeyName, 0);

    LoadString(hInstance, IDS_S1159, szKeyName, 20);
    LoadString(hInstance, IDS_1159, szRetVal, 20);
    i = GetProfileString( szWinHeader, szKeyName, szRetVal, &ClockDisp.szAMPM[0][0], 7);

    LoadString(hInstance, IDS_S2359, szKeyName, 20);
    LoadString(hInstance, IDS_2359, szRetVal, 20);
    ii = GetProfileString( szWinHeader, szKeyName, szRetVal, &ClockDisp.szAMPM[1][0], 7);

    nLeadZero = GetProfileInt( szWinHeader, "iTLzero", 0);

    LoadString(hInstance, IDS_STIME, szKeyName, 20);
    LoadString(hInstance, IDS_TIMESEP, szRetVal, 20);

    GetProfileString( szWinHeader, szKeyName, szRetVal, szRetVal, 20);
    ClockDisp.cTimeSep = szRetVal[0];

    /* get date format */
    LoadString(hInstance, IDS_SDATEFMT, szKeyName, 20);
    LoadString(hInstance, IDS_DFLTDATEFMT, szRetVal, 20);
    GetProfileString( szWinHeader, szKeyName, szRetVal, ClockDisp.szDateFmt, MAX_DATE_LEN-1 );
}


/*
 *  ClockInit()
 */

BOOL NEAR PASCAL ClockInit(HANDLE hInstance)
{
HDC       hDC;
HANDLE    hRes;
char      szData[5];
PWNDCLASS pClockClass;

    FormatInit(hInstance, TRUE);

    pClockClass = (PWNDCLASS)LocalAlloc( LPTR, sizeof(WNDCLASS));

    pClockClass->lpszClassName = szSection;
    pClockClass->lpszMenuName  = szSection;
    pClockClass->hbrBackground = (HBRUSH)NULL;
    pClockClass->style	       = CS_VREDRAW | CS_HREDRAW | CS_DBLCLKS;
    pClockClass->hInstance     = hInstance;
    pClockClass->lpfnWndProc   = ClockWndProc;
    pClockClass->hCursor       = LoadCursor(NULL, IDC_ARROW);
    pClockClass->hIcon         = NULL;

    if (!RegisterClass( pClockClass ))
        return(FALSE);

    LocalFree((HANDLE)pClockClass);

    /* Check the number of colors that the display is capable of. */
    hDC = GetDC( NULL );
    bColor = (GetDeviceCaps(hDC, NUMCOLORS) > 2);
    ReleaseDC( NULL, hDC );

    /* Load in pre-computed cosine values from resource file. */

    LoadString(hInstance, IDS_DATA, szData, 5);
    hRes = FindResource( hInstance, szSection, szData );

    if (hRes)
        hcirTab = LoadResource(hInstance, hRes);
    else
        return(FALSE);

    ClockDisp.hBitmap = NULL;

    return(TRUE);
}

/*
 *  SetMenuBar() - places or removes the menu bar, etc.
 *
 *  Based on the flags in ClockDisp structure (ie: do we want a menu/title
 *  bar or not?), adds or removes the window title and menu bar:
 *    Gets current style, toggles the bits, and re-sets the style.
 *    Must then resize the window frame and show it.
 */

void NEAR PASCAL SetMenuBar( HWND hWnd )
{
    static WORD wID;
    DWORD   dwStyle;

    dwStyle = GetWindowLong( hWnd, GWL_STYLE );
    if( ClockDisp.bNoTitle ) {
	/* remove caption & menu bar, etc. */
	dwStyle &= ~(WS_DLGFRAME | WS_SYSMENU |
		   WS_MINIMIZEBOX | WS_MAXIMIZEBOX );
	wID = SetWindowWord( hWnd, GWW_ID, 0 );
    } else {
	/* put menu bar & caption back in */
	dwStyle = WS_TILEDWINDOW | dwStyle;
	SetWindowWord( hWnd, GWW_ID, wID );
    }
    SetWindowLong( hWnd, GWL_STYLE, dwStyle );
    SetWindowPos( hWnd, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE |
	SWP_NOZORDER | SWP_FRAMECHANGED );
    ShowWindow( hWnd, SW_SHOW );
}


/*
 *  SaveClockOptions()
 */

void NEAR PASCAL SaveClockOptions( HWND hWnd )
{
    char    szInt[80];
    int     i = (int)IsZoomed(hWnd);

/* Bug 15058: Don't save the rectangle if we're maximized, assume it
 * has already been saved for restoration when maximization took place.
 *       18 October 1991           Clark Cyr
 */
    if( !ClockDisp.bIconic && !i)
	GetWindowRect( hWnd, &rCoordRect );

    wsprintf( szInt, "%i", i );
    WritePrivateProfileString(szSection, szMaximized, szInt, szIniFile);

    /* write current clock options */
    PrepareSavedFlags( szInt, &ClockDisp );
    WritePrivateProfileString(szSection, szOptions, szInt, szIniFile);

    /* write window position and size */
    PrepareSavedWindow( szInt, &rCoordRect );
    WritePrivateProfileString(szSection, szPosition, szInt, szIniFile);
}


/*
 *  ClockWndProc() 
 */

LONG FAR PASCAL ClockWndProc(register HWND hWnd,WORD message, WORD wParam, LONG lParam)
{
HMENU   hMenu;
char      szInt[2];      /* space for int to str conversion */
DWORD dwStyle;
RECT  rc;
static WORD  wID;
static BOOL  bTmpHide = FALSE;
static BOOL  bCantHide = FALSE;
PAINTSTRUCT ps;

    switch (message)
    {
        case WM_COMMAND:
        switch (wParam)
        {
            case IDM_ANALOG:
            case IDM_DIGITAL:
                if (wParam != ClockDisp.wFormat)
                {
                    /* Switch flag to other choice */
                    hMenu = GetMenu(hWnd);
                    CheckMenuItem(hMenu, ClockDisp.wFormat, MF_BYCOMMAND | MF_UNCHECKED);
		    CheckMenuItem(hMenu, ClockDisp.wFormat = wParam, MF_BYCOMMAND | MF_CHECKED);
		    if( wParam == IDM_ANALOG )
			EnableMenuItem( hMenu, IDM_SETFONT, MF_BYCOMMAND | MF_DISABLED | MF_GRAYED );
		    else
			EnableMenuItem( hMenu, IDM_SETFONT, MF_BYCOMMAND | MF_ENABLED );
		    ResetWinTitle( hWnd );
                    InvalidateRect(hWnd, (LPRECT)NULL, TRUE);
                }
            break;

	    case IDM_SETFONT:
		{
		CHOOSEFONT  cf;
                short cy, nOldFontHeight;

		/* calls the font chooser (in commdlg)
		 */
		cf.lStructSize = sizeof( CHOOSEFONT );
		cf.hwndOwner = hWnd;
		cf.hInstance = hInst;
		cf.lpTemplateName = MAKEINTRESOURCE(IDD_FONT);
		cf.hDC = NULL;
		cf.lpLogFont = &FontStruct;
		FontStruct.lfItalic = 0;
		FontStruct.lfWeight = FW_NORMAL;
		cf.Flags = CF_SCREENFONTS | CF_INITTOLOGFONTSTRUCT |
			   CF_NOSIMULATIONS | CF_ANSIONLY | CF_ENABLETEMPLATE |
			   CF_NOVECTORFONTS;
		cf.lpfnHook = (FARPROC) NULL;

                nOldFontHeight = FontStruct.lfHeight;
                cy = HIWORD(GetDialogBaseUnits());
/* 36 is the (height - 1) of the stc5 static control in font.dlg template */
                if (((36 * cy) / 8) < -FontStruct.lfHeight)
                   FontStruct.lfHeight = -((36 * cy) / 8);

		if( ChooseFont( &cf ) ) {
		    /* write new font info to ini file */
		    WritePrivateProfileString( szSection, szFontFileKey,
			FontStruct.lfFaceName, szIniFile );
		    bNewFont = TRUE;
		    InvalidateRect(hWnd, NULL, TRUE);
		}
                else  /* restore old height */
                    FontStruct.lfHeight = nOldFontHeight;
		break;
		}

	    case IDM_NOTITLE:
		goto toggle_title;

	    case IDM_SECONDS:
		/* toggle seconds option
		 */
		hMenu = GetMenu(hWnd);
		if( ClockDisp.bNoSeconds )
		{
		    CheckMenuItem( hMenu, IDM_SECONDS, MF_BYCOMMAND | MF_CHECKED );
		    ClockDisp.bNoSeconds = FALSE;
		} else {
		    CheckMenuItem( hMenu, IDM_SECONDS, MF_BYCOMMAND | MF_UNCHECKED );
		    ClockDisp.bNoSeconds = TRUE;
		}
		ClockTimerInterval( hWnd );
		FormatTimeStr();
		bNewFont = TRUE;
		InvalidateRect(hWnd, (LPRECT)NULL, TRUE);
		break;

	    case IDM_DATE:
		/* toggles date option
		 */
		hMenu = GetMenu(hWnd);
		if( ClockDisp.bNoDate )
		{
		    CheckMenuItem( hMenu, IDM_DATE, MF_BYCOMMAND | MF_CHECKED );
		    ClockDisp.bNoDate = FALSE;
		} else {
		    CheckMenuItem( hMenu, IDM_DATE, MF_BYCOMMAND | MF_UNCHECKED );
		    ClockDisp.bNoDate = TRUE;
		}
		bNewFont = TRUE;
		if( ClockDisp.wFormat == IDM_DIGITAL )
		    InvalidateRect(hWnd, (LPRECT)NULL, TRUE );
		else
		    ResetWinTitle( hWnd );
		break;

            case IDM_ABOUT:
                {
		ShellAbout(hWnd, szAppName, "", LoadIcon(hInst, "cckk"));
                break;
                }

            default:
                goto defproc;
            }
        break;

	case WM_MOUSEACTIVATE:
	    /* right button temporarily hides the window if topmost is
	     * enabled (window re-appears when right button is released).
	     * When this happens, we don't want to activate the clock window
	     * just before hiding it (it would look really bad), so we
	     * intercept the activate message.
	     */
	    if( GetAsyncKeyState( VK_RBUTTON ) & 0x8000 )
		return( MA_NOACTIVATE );
	    else
		goto defproc;
	    break;

	case WM_INITMENU:
	    bCantHide = TRUE;
	    goto defproc;

	case WM_MENUSELECT:
	    if( LOWORD( lParam ) == -1 )
		bCantHide = FALSE;
	    goto defproc;

	case WM_RBUTTONDOWN:
	case WM_NCRBUTTONDOWN:
	    /* right button temporarily hides the window, if the window
	     * is topmost, and if no menu is currently "active"
	     */
	    if( !bTmpHide && ClockDisp.bTopMost && !bCantHide )
	    {
		ShowWindow( hWnd, SW_HIDE );
		SetCapture( hWnd );
		bTmpHide = TRUE;
	    }
	    break;

	case WM_RBUTTONUP:
	case WM_NCRBUTTONUP:
	    /* if window is currently hidden, right button up brings it
	     * back. Must make sure we show it in its previous state - ie:
	     * minimized, maximized or normal.
	     */
	    if( bTmpHide )
	    {
		ReleaseCapture();
		if( ClockDisp.bIconic )
		    ShowWindow( hWnd, SW_SHOWMINNOACTIVE );
		else if( IsZoomed( hWnd ) )
		    ShowWindow( hWnd, SW_SHOWMAXIMIZED );
		else
		    ShowWindow( hWnd, SW_SHOWNOACTIVATE );
		bTmpHide = FALSE;
	    }
	    break;

	case WM_KEYDOWN:
	    /* ESC key toggles the menu/title bar (just like a double click
	     * on the client area of the window.
	     */
	    if( (wParam == VK_ESCAPE) && !(HIWORD( lParam ) & 0x4000) )
		goto toggle_title;
	    break;

	case WM_NCLBUTTONDBLCLK:
	    if( !ClockDisp.bNoTitle )
		/* if we have title bars etc. let the normal sutff take place */
		goto defproc;
	    /* else: no title bars, then this is actually a request to bring
	     * the title bars back...
	     */
	    /* fall through */

	case WM_LBUTTONDBLCLK:
toggle_title:
	    ClockDisp.bNoTitle = (ClockDisp.bNoTitle ? FALSE : TRUE );
	    SetMenuBar( hWnd );
	    break;

	case WM_NCHITTEST:
	    /* if we have no title/menu bar, clicking and dragging the client
	     * area moves the window. To do this, return HTCAPTION.
	     * Note dragging not allowed if window maximized, or if caption
	     * bar is present.
	     */
	    wParam = DefWindowProc(hWnd, message, wParam, lParam);
	    if( ClockDisp.bNoTitle && (wParam == HTCLIENT) && !IsZoomed(hWnd) )
		return HTCAPTION;
	    else
		return wParam;

        case WM_SIZE:
            bNewFont = TRUE;
            ClockSize(hWnd, LOWORD(lParam), HIWORD(lParam), wParam);
            UpdateWindow(hWnd);
            break;

        case WM_QUERYDRAGICON:
            return (LONG)LoadIcon(hInst, "cckk");

        case WM_DESTROY:
        {
            HCURSOR        hTempCursor;

            KillTimer(hWnd, TimerID);
            DeleteTools();
            if (hFont)
		DeleteObject(hFont);
	    if (hFontDate)
		DeleteObject(hFontDate);
	    if( ClockDisp.hBitmap )
		DeleteObject(ClockDisp.hBitmap);

            SetCapture(hWnd);
            hTempCursor=SetCursor(LoadCursor(NULL, IDC_WAIT));

	    SaveClockOptions( hWnd );

            PostQuitMessage(0);
            break;
        }

        case WM_WININICHANGE:
            /* FALSE indicates that we don't want to change the display format */
	    FormatInit(hInst, FALSE);
	    FormatDateStr( &oDate, ClockDisp.bIconic );
	    ResetWinTitle( hWnd );
	    FormatTimeStr();
	    bNewFont = TRUE;
            InvalidateRect(hWnd, (LPRECT)NULL, TRUE);
            break;

        case WM_PAINT:
            /* 25-Mar-1987. Added to force total repaint to solve
             * problem of garbage under second hand when hidden
             * by menu or popup.
             */
            InvalidateRect(hWnd, (LPRECT)NULL, TRUE);
	    BeginPaint(hWnd, &ps);
            ClockPaint(hWnd, ps.hdc, REPAINT);
	    EndPaint(hWnd, &ps);
            break;

        case WM_TIMECHANGE:
            /* Redraw. */
	    oDate.day = 0;
	    InvalidateRect(hWnd, (LPRECT)NULL, TRUE);
	    /* fall through */

        case WM_TIMER:
            ClockTimer(hWnd, wParam);
            break;

        case WM_SYSCOMMAND:
            switch (wParam)
            {
                case SC_MINIMIZE:
                    if (!IsZoomed(hWnd))
			GetWindowRect(hWnd, &rCoordRect);
		    if (ClockDisp.bTopMost)
		      {
		        ClockDisp.bTopMost = FALSE;
                        PostMessage(hWnd, WM_SYSCOMMAND, IDM_TOPMOST, 0L);
		      }
                    break;
		case SC_MAXIMIZE:
                    if (!IsIconic(hWnd))
			GetWindowRect(hWnd, &rCoordRect);
                    break;

		case IDM_TOPMOST:
		{
		/* toggles topmost option
		 */
		hMenu = GetSystemMenu(hWnd, FALSE);
		if( ClockDisp.bTopMost )
		{
		    CheckMenuItem( hMenu, IDM_TOPMOST, MF_BYCOMMAND | MF_UNCHECKED );
		    SetWindowPos( hWnd, HWND_NOTOPMOST, 0, 0, 0, 0,
                                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
		    ClockDisp.bTopMost = FALSE;
		} else {
		    CheckMenuItem( hMenu, IDM_TOPMOST, MF_BYCOMMAND | MF_CHECKED );
		    SetWindowPos( hWnd, HWND_TOPMOST, 0, 0, 0, 0,
                                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
		    ClockDisp.bTopMost = TRUE;
		}
		break;
		}

            }
            return(DefWindowProc(hWnd, message, wParam, lParam));
            break;

        case WM_SYSCOLORCHANGE:
            DeleteTools();
            CreateTools();
            break;

        case WM_ERASEBKGND:
            {
	    RECT rect;
	    HBRUSH  hBr;
	    DWORD   rgbCol;
	    HDC     hDC;

	    GetClientRect(hWnd, &rect);
	    hDC = GetDC( hWnd );
            SetBkMode(hDC, OPAQUE);

            /* Make a temp brush to color the background.  This is to
             * force use of a solid color so the hand motion is painted
             * correctly.
             */
	    rgbCol = GetNearestColor(hDC, GetSysColor(COLOR_BTNFACE));
	    /* CHECK RETURN VALUE!! */
            hBr = CreateSolidBrush(rgbCol);
        
	    FillRect((HDC)wParam, &rect, hBr);
	    ReleaseDC( hWnd, hDC );
            DeleteObject(hBr);
	    break;
            }


	case WM_ENDSESSION:
	    if( wParam )
		SaveClockOptions( hWnd );
	    break;

        default:
defproc:
        return(DefWindowProc(hWnd, message, wParam, lParam));
    }
    return(0L);
}



/*
 *  WinMain()
 */

int NEAR PASCAL WinMain(HANDLE hInstance, HANDLE hPrev, LPSTR lpszCmdLine, int cmdShow)
{
register HWND hWnd;
MSG        msg;
TIME       nTime;
PSTR       szTooMany;
HWND       hCtlAccel;
int	   iMaximized;
char	   czParseStr[ 80 ];
char	   czDfltFontFile[20];
char	   szTopmost[80];
HMENU	   hMenu;
HDC  	   hDC;
VOID (FAR PASCAL *lpfnRegisterPenApp)(WORD, BOOL) = NULL;

    LoadString(hInstance, IDS_APPNAME, szBuffer, BUFLEN);
    LoadString(hInstance, IDS_INIFILE, szIniFile, 20);
    LoadString(hInstance, IDS_USNAME, szSection, 30);

    if (hPrev)
    {
	GetInstanceData(hPrev, (PSTR)&hWindow, sizeof(HWND));
        hCtlAccel = GetLastActivePopup(hWindow);
        SetWindowPos(hWindow, 0, 0, 0, 0, 0,
                     SWP_NOSIZE | SWP_NOMOVE | SWP_SHOWWINDOW);
        if (IsIconic(hWindow))
           ShowWindow(hWindow, SW_RESTORE);
        else
           SetActiveWindow(hCtlAccel);
        return FALSE;
    }

    if (!ClockInit(hInstance))
        return(FALSE);
    ClockCreate((HWND)NULL);

    LoadString(hInstance, IDS_APPNAME, szAppName, BUFLEN);

    /* Set monochrome flag */
    hDC = GetDC(NULL);
    if (GetDeviceCaps(hDC, NUMCOLORS) <= 2)
        fNoShadow = FNOSHAD_MONOCHROME;
    ReleaseDC(NULL, hDC);
    if (GetPrivateProfileInt( szSection, szNoShadow, 0, szIniFile ))
        fNoShadow |= FNOSHAD_USERSAYSNO;

    /* get window position and size from ini file */
    GetPrivateProfileString( szSection, szPosition, "", czParseStr,
	80, szIniFile );
    ParseSavedWindow( czParseStr, &rCoordRect );

    hWnd = CreateWindow( szSection,	 /* The class name.		*/
	    szSection,			 /* The window instance name.	*/
	    WS_TILEDWINDOW,
            rCoordRect.left, rCoordRect.top,
            rCoordRect.right, rCoordRect.bottom,
            NULL,
            NULL,
            hInstance,
            (LPSTR)NULL);

    hWindow=hWnd;

    // Loop if control panel time being changed.
    GetTime( &nTime );
    do
    {
	GetTime( &oTime);
    }
    while (nTime.second == oTime.second && nTime.minute == oTime.minute &&
           nTime.hour24 == oTime.hour24);
    ConvTime(&oTime);
    GetDate( &oDate );

    if (!SetTimer(hWnd, TimerID, OPEN_TLEN, 0L))
        {
        /* Windows only supports 16 public timers */
        szTooMany = (PSTR)LocalAlloc(LPTR, 160);
	LoadString(hInstance, IDS_TOOMANY, szTooMany, 160);
	MessageBox((HWND)NULL, szTooMany, szBuffer, MB_OK | MB_ICONHAND | MB_SYSTEMMODAL);
        DeleteTools();
        return(FALSE);
    }

    /* get font choice from ini file */
    LoadString(hInstance, IDS_FONTFILE, czDfltFontFile, 20);
    LoadString(hInstance, IDS_FONTCHOICE, szFontFileKey, 20);
    GetPrivateProfileString( szSection, szFontFileKey, czDfltFontFile,
	FontStruct.lfFaceName, 20, szIniFile );
    FontStruct.lfPitchAndFamily = FF_SWISS | VARIABLE_PITCH;
    FontStruct.lfCharSet = ANSI_CHARSET;
    FontStruct.lfWeight = FW_NORMAL;
    FontStruct.lfQuality = DEFAULT_QUALITY;
    FontStruct.lfUnderline = FALSE;
    FontStruct.lfStrikeOut = FALSE;
    FontStruct.lfEscapement = 0;
    FontStruct.lfOrientation = 0;
    FontStruct.lfOutPrecision = OUT_DEFAULT_PRECIS;
    FontStruct.lfClipPrecision = CLIP_DEFAULT_PRECIS;


    /* get clock options from ini file */
    GetPrivateProfileString(szSection, szOptions, "", czParseStr, 80, szIniFile);
    ParseSavedFlags( czParseStr, &ClockDisp );

    FormatTimeStr();
    FormatDateStr( &oDate, ClockDisp.bIconic );

    hMenu = GetMenu( hWnd );
    /* Check the default menu item either analog or digital */
    CheckMenuItem( hMenu, ClockDisp.wFormat, MF_BYCOMMAND | MF_CHECKED );
    if( ClockDisp.wFormat == IDM_ANALOG )
	EnableMenuItem( hMenu, IDM_SETFONT, MF_BYCOMMAND | MF_DISABLED | MF_GRAYED );

    if( !ClockDisp.bNoSeconds )
    {
	CheckMenuItem( hMenu, IDM_SECONDS, MF_BYCOMMAND | MF_CHECKED );
	ClockTimerInterval( hWnd );
    }
    if( !ClockDisp.bNoDate )
    {
	CheckMenuItem( hMenu, IDM_DATE, MF_BYCOMMAND | MF_CHECKED );
	ResetWinTitle( hWnd );
    }
    hMenu = GetSystemMenu( hWnd, FALSE );
    AppendMenu( hMenu, MF_SEPARATOR, 0, NULL );

    LoadString(hInstance, IDS_TOPMOST, szTopmost, 79);

    if( ClockDisp.bTopMost )
    {
	AppendMenu( hMenu, MF_ENABLED | MF_CHECKED | MF_STRING, IDM_TOPMOST,
		    szTopmost );
	SetWindowPos( hWnd, -1, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE );
    } else
	AppendMenu( hMenu, MF_ENABLED | MF_UNCHECKED | MF_STRING, IDM_TOPMOST,
		    szTopmost );

    if( ClockDisp.bNoTitle )
    {
	SetMenuBar( hWnd );
    }

    hInst = hInstance;

    if (!ClockDisp.bIconic)
    {
	iMaximized=GetPrivateProfileInt( szSection, szMaximized, 0, szIniFile);
        if (iMaximized)
            ShowWindow(hWnd, SW_MAXIMIZE);
        else
        {
            ShowWindow(hWnd, cmdShow);
	    GetWindowRect(hWnd, &rCoordRect);
        }
    }
    else
        ShowWindow(hWnd, SW_MINIMIZE);

    if (lpfnRegisterPenApp = GetProcAddress(GetSystemMetrics(SM_PENWINDOWS),
	  "RegisterPenApp"))
	(*lpfnRegisterPenApp)(1, TRUE);

    while (GetMessage((LPMSG)&msg, NULL, 0, 0))
        {
	TranslateMessage( &msg );
	DispatchMessage( &msg );
        }

    if (lpfnRegisterPenApp)
	(*lpfnRegisterPenApp)(1, FALSE);

    return(msg.wParam);
}
