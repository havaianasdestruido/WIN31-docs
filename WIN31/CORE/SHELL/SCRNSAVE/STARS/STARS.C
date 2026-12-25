/*

STARS.C

Starfield simulator screensaver.

*/

#include            <windows.h>
#include            "cparrow.h"
#include            "scrnsave.h"
#include            "stars.dlg"
#include            "strings.h"

#define     SCOPE       256
#define     MAXWARP     10              // Maximum warp speed
#define     MINWARP     0               // Minimum warp speed
#define     CLICKRANGE (MAXWARP-MINWARP)// Range for WarpSpeed scroll bar
#define     MINSTARS    10              // Minimum number of stars in field
#define     MAXSTARS    200             // Maximum number of stars in field
#define     WARPFACTOR  10              // Warp Factor 10 Mr. Sulu!
#define     SIZE        64
#define     DEF_DENSITY 25              // Default number of stars in field
#define     RAND(x)     ((rand() % (x))+1)
#define     ZRAND(x)    (rand() % (x))
#define     MINTIMERSPEED 50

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

void PASCAL srand(DWORD);
WORD PASCAL rand(void);
void CreateStar(WORD);
long GetDlgItemLong(HWND, WORD, BOOL *, BOOL);
long GetPrivateProfileLong(PSTR, PSTR, long);
void GetIniEntries(void);
BOOL RegisterArrowClass(HANDLE);

DWORD dwRand;                           // Current random seed
char  szAppName [40];                   // room for .INI section name
char  szWarpSpeed [] = "WarpSpeed";     // .INI WarpSpeed key
char  szDensity [] = "Density";         // .INI Density key
long  nX[MAXSTARS],
      nY[MAXSTARS],
      nZ[MAXSTARS];
WORD  wXScreen,
      wYScreen,
      wX2Screen,
      wY2Screen;
WORD  wWarpSpeed,                       // Global WarpSpeed value
      wDensity;                         // Global starfield density value
BOOL  fPasswordProtected;

extern HANDLE hMainInstance;            // Handle to current instance
extern WORD   MyHelpMessage;

/* This is the main window procedure to be used when the screen saver is 
    activated in a screen saver mode ( as opposed to configure mode ).  This
    function must be declared as an EXPORT in the EXPORTS section of the
    DEFinition file... */

LONG FAR PASCAL ScreenSaverProc (hWnd, message, wParam, lParam)
HWND                hWnd;
unsigned            message;
WORD                wParam;
LONG                lParam;
{
RECT                rRect;
WORD                wLoop;
static WORD         wTimer;
static WORD         wWarp;
static WORD         wTimerSet=MINTIMERSPEED;
static WORD         wCurrentWarp;
static int          nPassCount=0;
int                 nXTemp,nYTemp,nTemp;
BOOL                fHyperSpace = TRUE;
HDC                 hDC;

    switch(message)
    {
        case WM_CREATE:
            /* Do anything that you need to do when you initialize the window
                here... */
            GetIniEntries();
            srand(GetCurrentTime());
            wX2Screen = (wXScreen = GetSystemMetrics(SM_CXSCREEN))/2;
            wY2Screen = (wYScreen = GetSystemMetrics(SM_CYSCREEN))/2;
            for(wLoop=0;wLoop<wDensity;wLoop++)
                CreateStar(wLoop);
            wWarp = wWarpSpeed*WARPFACTOR + WARPFACTOR;// ZRAND(((wWarpSpeed)*WARPFACTOR)+1)+1;
            wTimer = SetTimer(hWnd,1,wTimerSet,NULL);
            break;

        case WM_TIMER:
        {
            MSG msg;

            hDC = GetDC(hWnd);
            /* Begin to loop through each star, accelerating so it seems that
                we are traversing the starfield... */
            for(wLoop=0;wLoop<wDensity;wLoop++)
            {
                nXTemp = (int)((nX[wLoop]*(long)(SCOPE*WARPFACTOR))/nZ[wLoop])
                       +wX2Screen;
                nYTemp = (int)((nY[wLoop]*SCOPE*WARPFACTOR)/nZ[wLoop])
                       +wY2Screen;
                nTemp = (int)((SCOPE*WARPFACTOR - nZ[wLoop])/
                       (SIZE*WARPFACTOR))+1;
                PatBlt(hDC,nXTemp,nYTemp,nTemp,nTemp,BLACKNESS);

                if(wCurrentWarp < wWarp)
                    wCurrentWarp++;
                else if(wCurrentWarp > wWarp)
                    wCurrentWarp--;
                nZ[wLoop] = max(0,(int)(nZ[wLoop]-wCurrentWarp));
                if(!nZ[wLoop])
                    CreateStar(wLoop);
                nXTemp = (int)((nX[wLoop]*(long)(SCOPE*WARPFACTOR))/nZ[wLoop])+
                    wX2Screen;
                nYTemp = (int)((nY[wLoop]*SCOPE*WARPFACTOR)/nZ[wLoop])
                    +wY2Screen;
                if((nXTemp < 0 || nYTemp < 0) || 
                    ((WORD)nXTemp > wXScreen || (WORD)nYTemp > wYScreen))
                {
                    CreateStar(wLoop);
                    nXTemp = (int)((nX[wLoop]*(long)(SCOPE*WARPFACTOR))
                        /nZ[wLoop])+wX2Screen;
                    nYTemp = (int)((nY[wLoop]*SCOPE*WARPFACTOR)/nZ[wLoop])
                        +wY2Screen;
                }
                nTemp = (int)((SCOPE*WARPFACTOR - nZ[wLoop])/
                    (SIZE*WARPFACTOR))+1;
                PatBlt(hDC,nXTemp,nYTemp,nTemp,nTemp,WHITENESS);
            }
            ReleaseDC(hWnd,hDC);
              
            if (PeekMessage(&msg, hWnd, WM_TIMER, WM_TIMER, PM_REMOVE))
            {
              // There is another WM_TIMER message in the queue.  We have
              // removed it, but now we want to adjust the timer a bit so
              // hopefully we won't get another WM_TIMER message before we
              // finish the screen update. (bug #8423)  TG:11/25/91

              wTimerSet+=10;
              SetTimer(hWnd, 1, wTimerSet, NULL);
              nPassCount=0;
            }
            else
              ++nPassCount;

            if (nPassCount>=100)
            {
              nPassCount=0;
              wTimerSet-=100;
              if ((int)wTimerSet<MINTIMERSPEED)
                wTimerSet=MINTIMERSPEED;
              SetTimer(hWnd, 1, wTimerSet, NULL);
            }
        }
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
            if(wTimer)
                KillTimer(hWnd,wTimer);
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

                case ID_HELP:
DoHelp:
                    fHelpActive=WinHelp(hDlg, szHelpFile, HELP_CONTEXT, IDH_DLG_STARSIM);
                    if (!fHelpActive)
                        MessageBox(hDlg, szNoHelpMemory, szName, MB_OK);
                    break;
            }
            break;
        default:
            if (message==MyHelpMessage)
                goto DoHelp;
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

void CreateStar(wIndex)
WORD wIndex;
{
    nX[wIndex] = (long)((int)(ZRAND(wXScreen))-(int)wX2Screen);
    nY[wIndex] = (long)((int)(ZRAND(wXScreen))-(int)wY2Screen);
    nZ[wIndex] = SCOPE*WARPFACTOR;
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
    LoadString(hMainInstance, idsName, szName, TITLEBARNAMELEN);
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
    if (wWarpSpeed > MAXWARP)
        wWarpSpeed=MINWARP+((MAXWARP-MINWARP)/2);

    wDensity = GetPrivateProfileInt(szAppName, szDensity, DEF_DENSITY, szIniFile);
    if(wDensity > MAXSTARS)
        wDensity = MAXSTARS;
    if(wDensity < MINSTARS)
        wDensity = MINSTARS;

    if((fPasswordProtected = GetPrivateProfileInt(szAppName, szIsPassword, 0, szIniFile)) != 0)
        fPasswordProtected = 1;
}
