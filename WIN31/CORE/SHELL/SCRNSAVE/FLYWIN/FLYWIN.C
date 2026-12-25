//
//
// FLYWIN.C
//
// Flying Windows Logo screensaver.
//
// History:
//   12/05/91 - mikegi added T2 saver if T2 Enabled
//
//

#include <windows.h>
#include "cparrow.h"
#include "scrnsave.h"
#include "flywin.dlg"
#include "strings.h"

#define SCOPE         256
#define MAXWARP       10                 // Maximum warp speed
#define MINWARP       0                  // Minimum warp speed
#define CLICKRANGE    (MAXWARP-MINWARP)  // Range for WarpSpeed scroll bar
#define MINSTARS      10                 // Minimum number of stars in field
#define MAXSTARS      200                // Maximum number of stars in field
#define WARPFACTOR    10                 // Warp Factor 10 Mr. Sulu!
#define SIZE          64
#define DEF_DENSITY   25                 // Default number of stars in field
#define RAND(x)       ((rand() % (x))+1)
#define ZRAND(x)      (rand() % (x))
#define MINTIMERSPEED 50

void PASCAL srand(DWORD);
WORD PASCAL rand(void);
void CreateStar(WORD);
long GetDlgItemLong(HWND, WORD, BOOL *, BOOL);
long GetPrivateProfileLong(PSTR, PSTR, long);
void GetIniEntries(void);
BOOL RegisterArrowClass(HANDLE);

char szName[TITLEBARNAMELEN];
char szIsPassword[22];
char szIniFile[MAXFILELEN];
char szScreenSaver[22];
char szPassword[16];
char szDifferentPW[BUFFLEN];
char szChangePW[30];
char szBadOldPW[BUFFLEN];
char szHelpFile[MAXFILELEN];
char szNoHelpMemory[BUFFLEN];
UINT MyHelpMessage;
FARPROC fpMessageFilter;



DWORD dwRand;                            // Current random seed
char  szAppName[40];                     // room for .INI section name
char  szWarpSpeed[]  = "WarpSpeed";      // .INI WarpSpeed key
char  szDensity[]    = "Density";        // .INI Density key

//-------------------------------------------------------------

long  *nX, *nY, *nZ;                     // Star Coordinates
int   *Color;                            // Star Color
int   *XOld, *YOld, *SizeOld;            // Last Position

//-------------------------------------------------------------

//long  nX[MAXSTARS], nY[MAXSTARS], nZ[MAXSTARS];          // Star Coordinates
//int   Color[MAXSTARS];                                   // Star Color
//int   XOld[MAXSTARS], YOld[MAXSTARS], SizeOld[MAXSTARS]; // Last Position

WORD  wXScreen,
      wYScreen,
      wX2Screen,
      wY2Screen;

WORD  wWarpSpeed,                        // Global WarpSpeed value
      wDensity;                          // Global starfield density value


BOOL  fPasswordProtected;

extern HANDLE hMainInstance;             // Handle to current instance
extern WORD   MyHelpMessage;


BOOL  bT2Enabled = FALSE;

int   nPassCount = 0;
WORD  wWarp;
WORD  wTimerSet = MINTIMERSPEED;
WORD  wCurrentWarp;
DWORD dwOldTime;


//*****************************************************************************
//*********************   C R E A T E   T 2   F O N T   ***********************
//*****************************************************************************

#define FONTINC   2
#define MAXFONTS  128


//-------------------------------------------------------------

HFONT  *ahFonts;                  // Array of handles to fonts

//-------------------------------------------------------------

//HFONT  ahFonts[MAXFONTS];         // Array of handles to fonts

LOGFONT lf;

HFONT CreateT2Font( int iHeight )
 {
  if( iHeight < 1 ) iHeight = 1;
  if( iHeight > FONTINC*MAXFONTS-1 ) iHeight = FONTINC*MAXFONTS-1;

  iHeight /= FONTINC;
  if( iHeight == 0 ) iHeight = 1;

  if( ahFonts[iHeight] ) return ahFonts[iHeight];

//  memset( &lf, 0, sizeof(lf) );

  lstrcpy( lf.lfFaceName, "Wingdings" );
  lf.lfHeight       = iHeight * FONTINC;
  lf.lfCharSet      = SYMBOL_CHARSET;
  lf.lfOutPrecision = OUT_TT_PRECIS;

  ahFonts[iHeight] = CreateFontIndirect( &lf );

  return (ahFonts[iHeight] ? ahFonts[iHeight] : GetStockObject(ANSI_VAR_FONT));
 }


//*****************************************************************************
//********************   D I S P L A Y   S T R I N G   ************************
//*****************************************************************************

BYTE bc = 255;

void DrawString( HDC hdc, int x, int y, int zScale, int iColor )
 {
  HFONT hFont, hFontOld;

  hFont    = CreateT2Font( zScale );
  hFontOld = SelectObject( hdc, hFont );

  SetTextColor( hdc, PALETTEINDEX( iColor ) );
  TextOut( hdc, x, y, &bc, 1 );

  SelectObject( hdc, hFontOld );
 }


//*****************************************************************************
//*************************   T I M E R   P R O C   ***************************
//*****************************************************************************
//
// Begin to loop through each star, accelerating so it seems that
//  we are traversing the starfield...

void TimerProc( HWND hWnd )
 {
  HDC  hDC;
  WORD wLoop;
  int  x, y, Size;
  MSG  msg;

  WORD wLocalDensity;
  long SizeWarpFactor;


  HBRUSH hBrush[16];



  hDC = GetDC( hWnd );

  SetBkColor( hDC, PALETTEINDEX(0) );
  SetBkMode( hDC, TRANSPARENT );
  SetTextAlign( hDC, TA_CENTER | TA_BASELINE );


  if( bT2Enabled )
    {
     wLocalDensity  = wDensity; //  / 10;
     SizeWarpFactor = 2*WARPFACTOR;
    }
   else
    {
     wLocalDensity  = wDensity;
     SizeWarpFactor = SIZE*WARPFACTOR;
     for( wLoop = 0; wLoop < 16; wLoop++ )
      {
       hBrush[wLoop] = CreateSolidBrush( PALETTEINDEX(wLoop) );
      }
    }

  for( wLoop = 0; wLoop < wLocalDensity; wLoop++ )
   {

   //----------------------  Figure out new position  -------------------------

    if(       wCurrentWarp < wWarp )
      wCurrentWarp++;
     else if( wCurrentWarp > wWarp )
      wCurrentWarp--;

    nZ[wLoop] = max( 0, (int)(nZ[wLoop] - wCurrentWarp) );

    if( !nZ[wLoop] ) CreateStar( wLoop );

    x = (int)((nX[wLoop]*(long)(SCOPE*WARPFACTOR))/nZ[wLoop]) + wX2Screen;
    y = (int)((nY[wLoop]*SCOPE*WARPFACTOR)/nZ[wLoop])         + wY2Screen;

    if( (x < 0             || y < 0            ) ||
        (x > (int)wXScreen || y > (int)wYScreen)    )
     {
      CreateStar( wLoop );
      x = (int)((nX[wLoop]*(long)(SCOPE*WARPFACTOR)) / nZ[wLoop]) + wX2Screen;
      y = (int)((nY[wLoop]*SCOPE*WARPFACTOR)/nZ[wLoop])           + wY2Screen;
     }

//    Size = (int)((SCOPE*WARPFACTOR - nZ[wLoop])/ (SIZE*WARPFACTOR))+1;

    Size = (int)((SCOPE*WARPFACTOR - nZ[wLoop])/ SizeWarpFactor )+1;


   //------------------------  Erase old, draw new  ---------------------------

    if( bT2Enabled )
      {
       DrawString( hDC, XOld[wLoop], YOld[wLoop], SizeOld[wLoop], 0 );
       DrawString( hDC, x, y, Size, Color[wLoop] );
      }
     else
      {
       RECT rc;

       PatBlt( hDC, XOld[wLoop], YOld[wLoop], SizeOld[wLoop], SizeOld[wLoop], BLACKNESS );
//       PatBlt( hDC, x, y, Size, Size, WHITENESS );

       rc.left   = x;
       rc.top    = y;
       rc.right  = x + Size;
       rc.bottom = y + Size;
       FillRect( hDC, &rc, hBrush[Color[wLoop]] );
      }

    XOld[wLoop]    = x;
    YOld[wLoop]    = y;
    SizeOld[wLoop] = Size;
   }

  ReleaseDC(hWnd,hDC);
    
  if( PeekMessage( &msg, hWnd, WM_TIMER, WM_TIMER, PM_REMOVE ) )
    {
     // There is another WM_TIMER message in the queue.  We have
     // removed it, but now we want to adjust the timer a bit so
     // hopefully we won't get another WM_TIMER message before we
     // finish the screen update. (bug #8423)  TG:11/25/91
   
     wTimerSet += 10;
     SetTimer( hWnd, 1, wTimerSet, NULL );
     nPassCount = 0;
    }
   else
    {
     ++nPassCount;
    }

  if( nPassCount >= 100 )
   {
    nPassCount = 0;
    wTimerSet -= 100;
    if( (int)wTimerSet < MINTIMERSPEED ) wTimerSet = MINTIMERSPEED;
    SetTimer( hWnd, 1, wTimerSet, NULL );
   }

//  PeekMessage( &msg, hWnd, WM_TIMER, WM_TIMER, PM_REMOVE );

  if( !bT2Enabled )
   {
    for( wLoop = 0; wLoop < 16; wLoop++ )
     {
      DeleteObject( hBrush[wLoop] );
     }
   }
 }


//*****************************************************************************
//******************   S C R E E N   S A V E R   P R O C   ********************
//*****************************************************************************
//
// This is the main window procedure to be used when the screen saver is 
//  activated in a screen saver mode ( as opposed to configure mode ).  This
//  function must be declared as an EXPORT in the EXPORTS section of the
//  DEFinition file...

LONG FAR PASCAL ScreenSaverProc( HWND hWnd, unsigned message, WORD wParam, LONG lParam )
 {
  RECT         rRect;
  WORD         wLoop;
  BOOL         fHyperSpace = TRUE;
  static WORD  wTimer;

  RASTERIZER_STATUS rs;

  switch( message )
   {
    case WM_CREATE:
        // Do anything that you need to do when you initialize the window here...

        GetIniEntries();

        rs.nSize = sizeof(rs);
        GetRasterizerCaps( &rs, sizeof(rs) );
        if( rs.wFlags & TT_ENABLED )  // If T2 Enabled, Check for Wingdings
         {
          HDC   hdc;
          HFONT hFont, hFontOld;
          char  szFace[LF_FACESIZE];

          hdc   = CreateIC( "DISPLAY", NULL, NULL, NULL );
          hFont = CreateFont( -56, 0, 0, 0, 0, 0, 0, 0, SYMBOL_CHARSET, 0, CLIP_TT_ALWAYS, 0, 0, "Wingdings" );

          hFontOld = SelectObject( hdc, hFont );
          GetTextFace( hdc, sizeof(szFace), szFace );
          SelectObject( hdc, hFontOld );

          DeleteObject( hFont );
          DeleteDC( hdc );

          if( lstrcmpi( szFace, "Wingdings" ) == 0 ) bT2Enabled = TRUE;
         }

        nX       = (PLONG)LocalAlloc( LPTR, wDensity*sizeof(LONG) );
        nY       = (PLONG)LocalAlloc( LPTR, wDensity*sizeof(LONG) );
        nZ       = (PLONG)LocalAlloc( LPTR, wDensity*sizeof(LONG) );
        XOld     = (PINT) LocalAlloc( LPTR, wDensity*sizeof(int)  );
        YOld     = (PINT) LocalAlloc( LPTR, wDensity*sizeof(int)  );
        SizeOld  = (PINT) LocalAlloc( LPTR, wDensity*sizeof(int)  );
        Color    = (PINT) LocalAlloc( LPTR, wDensity*sizeof(int)  );

        if( bT2Enabled )
         {
          ahFonts = (HFONT *)LocalAlloc( LPTR, MAXFONTS*sizeof(HFONT) );
          for( wLoop = 0; wLoop < MAXFONTS; wLoop++ ) ahFonts[wLoop] = NULL;
         }

        srand(GetCurrentTime());
        wX2Screen = (wXScreen = GetSystemMetrics(SM_CXSCREEN))/2;
        wY2Screen = (wYScreen = GetSystemMetrics(SM_CYSCREEN))/2;
        for( wLoop = 0; wLoop < wDensity; wLoop++ ) CreateStar( wLoop );
        wWarp  = wWarpSpeed * WARPFACTOR + WARPFACTOR;  // ZRAND(((wWarpSpeed)*WARPFACTOR)+1)+1;
        wTimer = SetTimer( hWnd, 1, wTimerSet, NULL );

        break;

    case WM_TIMER:
        TimerProc( hWnd );
        break;

    case WM_ERASEBKGND:
        /* If you want something put on the background, do it right here
            using wParam as a handle to a device context.  Remember to
            unrealize a brush if it is not a solid color.  If you do
            something here, you want to use the line:
                return 0l;
            So the program knows not to take the default action. Otherwise
            just use:
                break;
            */
        break;
        GetClientRect(hWnd,&rRect);
        FillRect(wParam,&rRect,GetStockObject(GRAY_BRUSH));            
        return 0l;

    case WM_DESTROY:
        /* Anything that needs to be deleted when the window is closed 
            goes here... */
        if( wTimer ) KillTimer( hWnd, wTimer );

        LocalFree( (HLOCAL)nX );
        LocalFree( (HLOCAL)nY );
        LocalFree( (HLOCAL)nZ );
        LocalFree( (HLOCAL)XOld );
        LocalFree( (HLOCAL)YOld );
        LocalFree( (HLOCAL)SizeOld );
        LocalFree( (HLOCAL)Color );

        if( bT2Enabled )
         {
          for( wLoop = 0; wLoop < MAXFONTS; wLoop++ )
                 if( ahFonts[wLoop] ) DeleteObject( ahFonts[wLoop] );
          LocalFree( (HLOCAL)ahFonts );
         }

        break;
   }

  /* Unless it is told otherwise, the program will take default actions... */
  return (DefScreenSaverProc(hWnd,message,wParam,lParam));
 }


//***************************************************************************

BOOL FAR PASCAL ScreenSaverConfigureDialog(hDlg, message, wParam, lParam)
HWND        hDlg;                       
unsigned    message;                    
WORD        wParam;                     
LONG        lParam;                     
{
BOOL        fError;                     // Error flag
static BOOL fHelpActive=FALSE;          // Is WinHelp active???
WORD        wTemp;                      
DWORD       dwTemp,dwTempSave;          
char        szTemp[20];                 // Temporary string buffer
static WORD wPause,wScroll;             
static HWND hWarpSpeed,                 // window handle of Speed scrollbar
            hIDOK,                      // window handle of OK button
            hSetPassword,               // window handle of SetPassword button
            hDensity;                   // window handle of Density EditControl
static WORD wIncScroll = 1;             // density spin button parameters
static WORD wStartScroll = 1;           
static WORD wStartPause = 1;            
static WORD wMaxScroll = 10;            
static WORD wPauseScroll = 20;          
static long lMinScroll = MINSTARS;
static long lMaxScroll = MAXSTARS;


    switch(message)
    {
        case WM_INITDIALOG:
            GetIniEntries();
            CheckDlgButton(hDlg, ID_PASSWORDPROTECT, fPasswordProtected);
            hWarpSpeed=GetDlgItem(hDlg, ID_SPEED);
            hIDOK=GetDlgItem(hDlg, IDOK);
            hDensity=GetDlgItem(hDlg, ID_DENSITY);
            SendMessage(hDensity, EM_LIMITTEXT, 3, NULL);
            hSetPassword=GetDlgItem(hDlg, ID_SETPASSWORD);
            EnableWindow(hSetPassword, fPasswordProtected);
            SetScrollRange(hWarpSpeed, SB_CTL, MINWARP, MAXWARP, FALSE);
            SetScrollPos(hWarpSpeed, SB_CTL, wWarpSpeed, TRUE);

            SetDlgItemInt(hDlg,ID_DENSITY,wDensity,FALSE);
            return TRUE;

        case WM_VSCROLL:
            wTemp = GetDlgItemInt(hDlg,ID_DENSITYARROW,&fError,FALSE);
            if(!wScroll)
            {
                wScroll = wStartScroll;
                wPause = wStartPause;
            }
            if(wPause < wPauseScroll)
                wPause ++;
            else
            {
                if(wScroll < wMaxScroll)
                    wScroll += wIncScroll;
            }
            dwTempSave =dwTemp = GetDlgItemLong(hDlg,ID_DENSITY,&fError,FALSE);
            switch(wParam)
            {
                case SB_LINEDOWN:
                    dwTemp = max(lMinScroll,(long)dwTemp-(long)wScroll);
                    break;
                case SB_LINEUP:
                    dwTemp = min(lMaxScroll,(long)dwTemp+(long)wScroll);
                    break;
                case SB_ENDSCROLL:
                    wScroll = wPause = 0;
                    break;
            }
            if(dwTemp != dwTempSave)
            {
                wsprintf(szTemp,"%ld",dwTemp);
                SetDlgItemText(hDlg,ID_DENSITY,szTemp);
            }
            break;

        case WM_HSCROLL:
            switch(wParam)
            {
                case SB_LINEUP:
                case SB_PAGEUP:
                    --wWarpSpeed;
                    break;
         
                case SB_LINEDOWN:
                case SB_PAGEDOWN:
                    ++wWarpSpeed;
                    break;

                case SB_THUMBPOSITION:
                    wWarpSpeed = LOWORD(lParam);
                    break;

                case SB_TOP:
                    wWarpSpeed = MINWARP;
                    break;

                case SB_BOTTOM:
                    wWarpSpeed = MAXWARP;
                    break;

                case SB_THUMBTRACK:
                case SB_ENDSCROLL:
                    return TRUE;
                    break;
            }
            if ((int)wWarpSpeed <= MINWARP)
                wWarpSpeed = MINWARP;
            if ((int)wWarpSpeed >= MAXWARP)
                wWarpSpeed = MAXWARP;

            SetScrollPos((HWND) HIWORD(lParam),SB_CTL, wWarpSpeed, TRUE);
            break;

        case WM_COMMAND:
            switch(wParam)
            {
                case ID_DENSITY:
                    if(HIWORD(lParam) == EN_UPDATE)
                    {
                        wTemp = GetDlgItemInt(hDlg,ID_DENSITY,&fError,FALSE);
                        fError = ((wTemp <= MAXSTARS) && (wTemp >= MINSTARS));
                        EnableWindow(GetDlgItem(hDlg,ID_DENSITYARROW),fError);
                        EnableWindow(GetDlgItem(hDlg,IDOK),fError);
                    }
                    break;
                case ID_PASSWORDPROTECT:
                    fPasswordProtected ^= 1;
                    CheckDlgButton(hDlg, wParam, fPasswordProtected);
                    EnableWindow(hSetPassword, fPasswordProtected);
                    break;

                case IDOK:
                    wTemp = GetDlgItemInt(hDlg,ID_DENSITY,&fError,FALSE);
                    wsprintf(szTemp,"%d",wTemp);
                    WritePrivateProfileString(szAppName,szDensity,szTemp, szIniFile);
                    wsprintf(szTemp, "%d", wWarpSpeed);
                    WritePrivateProfileString(szAppName,szWarpSpeed,szTemp, szIniFile);
                    wsprintf(szTemp, "%d", fPasswordProtected);
                    WritePrivateProfileString(szAppName, szIsPassword, szTemp, szIniFile);

                case IDCANCEL:
                    if (fHelpActive)
                        WinHelp(hDlg, szHelpFile, HELP_QUIT, NULL);
                    EndDialog(hDlg,wParam==IDOK);
                    return TRUE;

                case ID_SETPASSWORD:
                {
                    FARPROC fpDialog;

                    if((fpDialog = MakeProcInstance(DlgChangePassword,hMainInstance)) == NULL)
                        return FALSE;
                    DialogBox(hMainInstance, MAKEINTRESOURCE(DLG_CHANGEPASSWORD), 
                              hDlg, fpDialog);
                    FreeProcInstance(fpDialog);
                    SendMessage(hDlg, WM_NEXTDLGCTL, hIDOK, 1l);
                    break;
                }

//                case ID_HELP:
//DoHelp:
//                    fHelpActive=WinHelp(hDlg, szHelpFile, HELP_CONTEXT, IDH_DLG_STARSIM);
//                    if (!fHelpActive)
//                        MessageBox(hDlg, szNoHelpMemory, szName, MB_OK);
//                    break;
            }
            break;
//        default:
//            if (message==MyHelpMessage)
//                goto DoHelp;
    }
    return FALSE;
}

/* This procedure is called right before the dialog box above is created in
   order to register any child windows that are custom controls.  If no
   custom controls need to be registered, then simply return TRUE.
   Otherwise, register the child controls however is convenient... */

BOOL RegisterDialogClasses(hInst)
HANDLE hInst;
{
    RegisterArrowClass(hInst);
    return TRUE;
}

void PASCAL srand(dwSeed)
DWORD dwSeed;
{
    dwRand = dwSeed;
}

WORD PASCAL rand(void)
{
    dwRand = dwRand * 214013L + 2531011L;
    return (WORD)((dwRand >> 16) & 0xffff);
}

void CreateStar( WORD wIndex )
 {
  nX[wIndex] = (long)((int)(ZRAND(wXScreen))-(int)wX2Screen);
  nY[wIndex] = (long)((int)(ZRAND(wXScreen))-(int)wY2Screen);
  nZ[wIndex] = SCOPE*WARPFACTOR;

  Color[wIndex] = ZRAND(14) + 1;
 }

long GetDlgItemLong(hDlg, wID, pfTranslated, fSigned)
HWND hDlg;
WORD wID;
BOOL *pfTranslated;
BOOL fSigned;
{
char szTemp[20];
PSTR pszTemp;
long lTemp = 0l;
BOOL fNegative;

    if(!GetDlgItemText(hDlg,wID,szTemp,20))
        goto GetDlgItemLongError;
    szTemp[19] = '\0';
    pszTemp = szTemp;
    while(*pszTemp == ' ' || *pszTemp == '\t')
        pszTemp++;
    if((!fSigned && *pszTemp == '-') || !*pszTemp)
        goto GetDlgItemLongError;
    fNegative = (*pszTemp == '-') ? TRUE : FALSE;
    while(*pszTemp >= '0' && *pszTemp <= '9')
        lTemp = lTemp * 10l + (long)(*(pszTemp++) - '0');
    if(*pszTemp)
        goto GetDlgItemLongError;
    if(fNegative)
        lTemp *= -1;
    *pfTranslated = TRUE;
    return lTemp;
GetDlgItemLongError:
    *pfTranslated = FALSE;
    return 0l;
}

long GetPrivateProfileLong(pszApp, pszKey, lDefault)
PSTR pszApp,pszKey;
long lDefault;
{
long lTemp = 0l;
char szTemp[20];
PSTR pszTemp;

    if(!GetPrivateProfileString(pszApp,pszKey,"",szTemp,20, szIniFile))
        goto GetProfileLongError;
    szTemp[19] = '\0';
    pszTemp = szTemp;
    while(*pszTemp >= '0' && *pszTemp <= '9')
        lTemp = lTemp * 10l + (long)(*(pszTemp++) - '0');
    if(*pszTemp)
        goto GetProfileLongError;
    return lTemp;
GetProfileLongError:
    return lDefault;
}

void GetIniEntries(void)
 {
  LoadString(hMainInstance, idsName, szName, 14);
  LoadString(hMainInstance, idsAppName, szAppName, 40);

  //Load Common Strings from stringtable...
  LoadString(hMainInstance, idsIsPassword, szIsPassword, 22);
  LoadString(hMainInstance, idsIniFile, szIniFile, MAXFILELEN);
  LoadString(hMainInstance, idsScreenSaver, szScreenSaver, 22);
  LoadString(hMainInstance, idsPassword, szPassword, 16);
  LoadString(hMainInstance, idsDifferentPW, szDifferentPW, BUFFLEN);
  LoadString(hMainInstance, idsChangePW, szChangePW, 30);
  LoadString(hMainInstance, idsBadOldPW, szBadOldPW, 255);
  LoadString(hMainInstance, idsHelpFile, szHelpFile, MAXFILELEN);
  LoadString(hMainInstance, idsNoHelpMemory, szNoHelpMemory, BUFFLEN);

  wWarpSpeed = GetPrivateProfileInt(szAppName,szWarpSpeed,MINWARP + ((MAXWARP-MINWARP)/2), szIniFile);
  if( wWarpSpeed > MAXWARP ) wWarpSpeed = MINWARP + ((MAXWARP-MINWARP)/2);

  wDensity = GetPrivateProfileInt(szAppName, szDensity, DEF_DENSITY, szIniFile);
  if(wDensity > MAXSTARS) wDensity = MAXSTARS;
  if(wDensity < MINSTARS) wDensity = MINSTARS;

  if((fPasswordProtected = GetPrivateProfileInt(szAppName, szIsPassword, 0, szIniFile)) != 0)
      fPasswordProtected = 1;
 }
