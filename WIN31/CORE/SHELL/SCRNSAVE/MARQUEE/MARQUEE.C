/*
marquee.c
This is a screen saver that can easily be added onto...
*/

#include            <windows.h>
#include            <commdlg.h>
#include            <dlgs.h>
#include            <string.h>
#include            "scrnsave.h"
#include            "marquee.h"
#include            "strings.h"

typedef struct 
{
    HWND        hDlg;
    WORD        wID;
    HDC         hDC;
} INFOSTRUCT;
typedef INFOSTRUCT far * LPINFOSTRUCT;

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

WORD PWM_NEWSPEED;
WORD PWM_NEWPOSITION;
#define BUFFER_LEN      255
#define COUNT             2
#define MAX_SPEED        10
#define DEF_SPEED        10
#define DIV_SPEED         3

#define NATTRIBUTES       5
#define UNDERLINE         0
#define STRIKEOUT         1
#define ITALIC            2
#define MODE              3
#define BOLD              4

#define APPNAMEBUFFERLEN  40

#define DEFAULT_TEXT_COLOR	RGB(255,0,255)
#define DEFAULT_SCREEN_COLOR	RGB(0,0,0)

char szAppName[APPNAMEBUFFERLEN];       // Section name in CONTROL.INI
char szDefaultText[BUFFER_LEN];         // Buffer for default Marquee text
char szFormatText[TITLEBARNAMELEN];     // Name in font formatting dlg.

char szFontName[]="Font";               // CONTROL.INI key values
char szSizeName[]="Size";
char szTextName[]="Text";
char szTColorName[]="TextColor";
char szBColorName[]="BackgroundColor";
char szAttributes[]="Attributes";
char szSpeedName[]="Speed";
char szCharSetName[]="CharSet";
char szShowTextName[]="showtext";

char szBuffer[BUFFER_LEN];              // Text to display in Marquee
char szFaceName[LF_FACESIZE];           // Font face name to use...
char szDefFontName[LF_FACESIZE];
BOOL fMode;                             // Mode of ScreenSaver
char fUnderline='0';
char fStrikeOut='0';
char fItalic='0';
char fBold='0';
BOOL fPasswordProtected;                // Global PasswordProtected flag
extern HANDLE hMainInstance;            // Global handle current instance
extern WORD MyHelpMessage;
HFONT hfontMessage = NULL;
DWORD dwTColor;                         // Global text color
DWORD dwBColor;                         // Global background color
BYTE  bCharSet;
DWORD dwRand = 1L;

BOOL  fHelpActive=FALSE;

#define RAND(x)  ((rand() % ((x==0)?1:x))+1)
#define ZRAND(x)  (rand() % ((x==0)?1:x))

// Function prototypes...

void       PASCAL srand(DWORD);
WORD       PASCAL rand(void);
LONG  FAR  PASCAL ShowTextProc(HWND, unsigned, WORD, LONG);
int   FAR  PASCAL GetHeightFromPointSize(int);
void  NEAR PASCAL FillR(HDC, LPRECT, DWORD);
void  NEAR PASCAL FrameR(HDC, LPRECT, DWORD, int);
void  NEAR PASCAL PatB(HDC, int, int, int, int, DWORD);
void       PASCAL GetAttributes(void);
DWORD NEAR PASCAL GetProfileRgb(LPSTR, LPSTR, DWORD);
WORD              AtoI(LPSTR);
BOOL  FAR  PASCAL ChooseFontHookProc(HWND, WORD, WORD, LONG);

//***************************************************************************

void LoadStrings(void)
{
    LoadString(hMainInstance, idsName, szName, TITLEBARNAMELEN);
    LoadString(hMainInstance, idsAppName, szAppName, 40);
    LoadString(hMainInstance, idsDefaultText, szDefaultText, BUFFER_LEN);
    LoadString(hMainInstance, idsIsPassword, szIsPassword, 22);
    LoadString(hMainInstance, idsIniFile, szIniFile, MAXFILELEN);
    LoadString(hMainInstance, idsScreenSaver, szScreenSaver, 22);
    LoadString(hMainInstance, idsPassword, szPassword, 16);
    LoadString(hMainInstance, idsDifferentPW, szDifferentPW, BUFFER_LEN);
    LoadString(hMainInstance, idsChangePW, szChangePW, 30);
    LoadString(hMainInstance, idsBadOldPW, szBadOldPW, BUFFER_LEN);
    LoadString(hMainInstance, idsHelpFile, szHelpFile, MAXFILELEN);
    LoadString(hMainInstance, idsNoHelpMemory, szNoHelpMemory, BUFFLEN);
    LoadString(hMainInstance, idsFormatText, szFormatText, BUFFLEN);
    LoadString(hMainInstance, idsDefFontName, szDefFontName, LF_FACESIZE);
}

//***************************************************************************

/* This is the main window procedure to be used when the screen saver is 
    activated in a screen saver mode ( as opposed to configure mode ).  This
    function must be declared as an EXPORT in the EXPORTS section of the
    DEFinition file... */

LONG FAR PASCAL ScreenSaverProc(hWnd, message, wParam, lParam)
HWND                hWnd;
unsigned            message;
WORD                wParam;
LONG                lParam;
{
RECT                rRect;
static WORD         wSize;
static WORD         wHeight;
static WORD         wTimer;
static WORD         wX;
static WORD         wY;
static WORD         wCount;
static DWORD        dwExtent;
static WORD         wLength;
static WORD         wSpeed;
static WORD         wVelocity;
static HBRUSH       hbrTemp;
static TEXTMETRIC   tm;
HBRUSH              hbrOld;
HFONT               hfontOld;
HDC                 hDC;

    switch(message)
    {
        case WM_CREATE:
            LoadStrings();
            GetAttributes();
            /* Get the info necessary to create the font... */
            GetPrivateProfileString(szAppName,szFontName,szDefFontName,szFaceName,
                LF_FACESIZE, szIniFile);
            bCharSet = (BYTE)(WORD)GetPrivateProfileInt(szAppName,szCharSetName,
                (WORD)ANSI_CHARSET, szIniFile);
            wSize = GetPrivateProfileInt(szAppName,szSizeName,NULL, szIniFile);
            // wSize is in POINTS, we need to convert it to LogicalUnits...
            wSize=GetHeightFromPointSize(wSize);

            hfontMessage = CreateFont(wSize,0,0,0,
                (fBold     =='0')?FW_NORMAL:FW_BOLD,
                (BYTE)((fItalic   =='0')?0:1),
                (BYTE)((fUnderline=='0')?0:1),
                (BYTE)((fStrikeOut=='0')?0:1),
                bCharSet,
                OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,
                DEFAULT_PITCH|FF_DONTCARE,szFaceName);

            /* Get the text to display and figure out how long it is... */
            GetPrivateProfileString(szAppName,szTextName,szDefaultText,szBuffer,
                BUFFER_LEN-1, szIniFile);
            strcat(szDefaultText, "     ");
            wLength = lstrlen(szBuffer);
            hDC = GetDC(NULL);
            hfontOld = SelectObject(hDC,hfontMessage);
            dwExtent = GetTextExtent(hDC,szBuffer,wLength);
            GetTextMetrics(hDC,&tm);
            if (hfontOld)
                SelectObject(hDC,hfontOld);
            ReleaseDC(NULL,hDC);

            /* Get the dimensions of the screen... */
            wX = GetSystemMetrics(SM_CXSCREEN);
            wY = GetSystemMetrics(SM_CYSCREEN);
            wCount = wX;
            srand(GetCurrentTime());

            /* set everything up... */
            if(fMode)
                wHeight = ZRAND(wY - HIWORD(dwExtent));
            else
                wHeight = (wY - HIWORD(dwExtent))/2;

            if((int)(wSpeed = GetPrivateProfileInt(szAppName,szSpeedName,DEF_SPEED, szIniFile)) 
                < 1)
                wSpeed = 1;
            if(wSpeed > (MAX_SPEED*DIV_SPEED))
                wSpeed = MAX_SPEED*DIV_SPEED;

            dwTColor = GetProfileRgb(szAppName,szTColorName,DEFAULT_TEXT_COLOR);
            dwBColor = GetProfileRgb(szAppName,szBColorName,DEFAULT_SCREEN_COLOR);
            hbrTemp = CreateSolidBrush(dwBColor);

            /* Set the timer... */
            wTimer = SetTimer(hWnd,9,1,NULL);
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
            GetClientRect(hWnd,&rRect);
            FillRect(wParam,&rRect,hbrTemp);
            return 0l;
        case WM_TIMER:
        {
            RECT rc;

            rc.top=wHeight;
            rc.left=wCount;
            rc.bottom=wHeight+HIWORD(dwExtent);
            rc.right=wX;

            /* Add the new increment to the timer count, if we have not reached
                the integral part of the count, wait until we do... */
            wVelocity += wSpeed;
            if(wVelocity < DIV_SPEED)
                break;
            hDC = GetDC(hWnd);
            hfontOld = SelectObject(hDC,hfontMessage);
            SetTextColor(hDC,dwTColor);
            SetBkColor(hDC,dwBColor);
            ExtTextOut(hDC,wCount,wHeight,ETO_OPAQUE,&rc,szBuffer,wLength,NULL);
            if (hfontOld)
                SelectObject(hDC,hfontOld);

            /* Increment so it is ready for the next pass... */            
            if((int)wCount >= (int)(0-LOWORD(dwExtent)))
                wCount -= (wVelocity/DIV_SPEED)+1;
            else
            {
                hbrOld = SelectObject(hDC,hbrTemp);
                PatBlt(hDC,wSize,wHeight,((wVelocity/DIV_SPEED)+1)*1+
                    tm.tmMaxCharWidth*2,HIWORD(dwExtent),PATCOPY);
                if (hbrOld)
                    SelectObject(hDC,hbrOld);
                wCount = wX;
                if(fMode)
                    wHeight = ZRAND(wY - HIWORD(dwExtent));
            }
            ReleaseDC(hWnd,hDC);

            wVelocity = wVelocity % DIV_SPEED;
            break;
        }
        case WM_DESTROY:
            /* Anything that needs to be deleted when the window is closed 
                goes here... */
            if(wTimer)
                KillTimer(hWnd,wTimer);
            if(hfontMessage)
                DeleteObject(hfontMessage);
            DeleteObject(hbrTemp);
            break;
    }
    /* Unless it is told otherwise, the program will take default actions... */
    return (DefScreenSaverProc(hWnd,message,wParam,lParam));
}

//***************************************************************************

/*  This is where the code for the configure dialog box goes. It is a typical
    dialog box. The corresponding resource that is loaded is called
    'ScreenSaverConfigure' and is located in the ResourceCompiler file.
    Minimally (as in this case), this functions as an about box.  In this
    case, we also get the applications icon which must be defined as
    ID_APP... */

BOOL FAR PASCAL ScreenSaverConfigureDialog(hDlg, message, wParam, lParam)
HWND                hDlg;
unsigned            message;
WORD                wParam;
LONG                lParam;
{
WORD                wTemp,wPal;
static WORD         wSize;              // current font size selected.
HPALETTE            hPal;
RECT                rc;
static HWND         hIDOK, hSetPassword;
HDC                 hDC;
static LOGFONT      lfFont;
CHOOSEFONT          chfChooseFont;
FARPROC             lpfp;

    switch(message)
    {
        case WM_INITDIALOG:
            PWM_NEWSPEED=RegisterWindowMessage("PWM_NEWSPEED");
            PWM_NEWPOSITION=RegisterWindowMessage("PWM_NEWPOSITION");
            LoadStrings();
            GetAttributes();
            hIDOK=GetDlgItem(hDlg, IDOK);
            hSetPassword=GetDlgItem(hDlg, ID_SETPASSWORD);

            /* Fill up both of the color combo boxes and select the right
                entries... */
            hPal = GetStockObject(DEFAULT_PALETTE);
            GetObject(hPal,sizeof(int),(LPSTR)&wPal);
            for(wTemp=0;wTemp<wPal;wTemp++)
                SendDlgItemMessage(hDlg,ID_BGROUNDCOLOR,CB_ADDSTRING,0,
                    (LONG)(LPSTR)"a");

            dwBColor = GetProfileRgb(szAppName,szBColorName,DEFAULT_SCREEN_COLOR);
            wTemp = GetNearestPaletteIndex(hPal,dwBColor);
            SendDlgItemMessage(hDlg,ID_BGROUNDCOLOR,CB_SETCURSEL,wTemp,0l);
            GetPaletteEntries(hPal,wTemp,1,(LPPALETTEENTRY)(LPDWORD)&dwBColor);

            /* Get the mode of the marquee... */
            CheckRadioButton(hDlg,ID_CENTERED,ID_RANDOM,
                             fMode?ID_RANDOM:ID_CENTERED);
            SendDlgItemMessage(hDlg,ID_TEXTWINDOW,PWM_NEWPOSITION,fMode,0l);

            /* Set up the scroll bar to take care of speed... */
            SetScrollRange(GetDlgItem(hDlg,ID_SPEED),SB_CTL,1,MAX_SPEED*DIV_SPEED,
                FALSE);
            if((int)(wTemp = GetPrivateProfileInt(szAppName,szSpeedName,DEF_SPEED, szIniFile)) 
                < 1)
                wTemp = 1;
            if(wTemp > (MAX_SPEED*DIV_SPEED))
                wTemp = MAX_SPEED*DIV_SPEED;
            SetScrollPos(GetDlgItem(hDlg,ID_SPEED),SB_CTL,wTemp,TRUE);
            SendDlgItemMessage(hDlg,ID_TEXTWINDOW,PWM_NEWSPEED,wTemp,0l);

            /* Get the text from the .INI file entry and set up the edit box
                where the user enters the text to display... */
            SendDlgItemMessage(hDlg,ID_MARQUEETEXT,EM_LIMITTEXT,BUFFER_LEN-1,0l);
            GetPrivateProfileString(szAppName,szTextName,szDefaultText,szBuffer,
                BUFFER_LEN-1, szIniFile);
            SetWindowText(GetDlgItem(hDlg,ID_MARQUEETEXT),szBuffer);
          
            fPasswordProtected = GetPrivateProfileInt(szAppName, szIsPassword, 0, szIniFile);
            if (fPasswordProtected)
                fPasswordProtected = 1;
            CheckDlgButton(hDlg, ID_PASSWORDPROTECT, fPasswordProtected);
            EnableWindow(hSetPassword, fPasswordProtected);

            /* Get the info necessary to create the font... */
            GetPrivateProfileString(szAppName,szFontName, szDefFontName,szFaceName,
                LF_FACESIZE, szIniFile);
            bCharSet = (BYTE)(WORD)GetPrivateProfileInt(szAppName,szCharSetName,
                (WORD)ANSI_CHARSET, szIniFile);
            wSize = GetPrivateProfileInt(szAppName,szSizeName, 10, szIniFile);
            // wSize is in POINTS, we need to convert it to LogicalUnits...
            wSize=GetHeightFromPointSize(wSize);

            hfontMessage = CreateFont(wSize,0,0,0,
                (fBold     =='0')?FW_NORMAL:FW_BOLD,
                (BYTE)((fItalic   =='0')?0:1),
                (BYTE)((fUnderline=='0')?0:1),
                (BYTE)((fStrikeOut=='0')?0:1),
                bCharSet,
                OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,
                DEFAULT_PITCH|FF_DONTCARE,szFaceName);
            dwTColor = GetProfileRgb(szAppName,szTColorName,DEFAULT_TEXT_COLOR);

            lfFont.lfWeight   =(fBold     =='0')?FW_NORMAL:FW_BOLD,
            lfFont.lfItalic   =(fItalic   =='0')?(BYTE)0:(BYTE)1,
            lfFont.lfUnderline=(fUnderline=='0')?(BYTE)0:(BYTE)1,
            lfFont.lfStrikeOut=(fStrikeOut=='0')?(BYTE)0:(BYTE)1,
            lfFont.lfHeight=wSize;
            strcpy(lfFont.lfFaceName, szFaceName);

            return TRUE;

        case WM_HSCROLL:
            wTemp = GetScrollPos(GetDlgItem(hDlg,ID_SPEED),SB_CTL);
            switch(wParam)
            {
                case SB_PAGEDOWN:
                    wTemp += (DIV_SPEED-1);
                case SB_LINEDOWN:
                    wTemp += 1;
                    wTemp = min(MAX_SPEED*DIV_SPEED,wTemp);
                    break;
                case SB_PAGEUP:
                    wTemp -= (DIV_SPEED-1);
                case SB_LINEUP:
                    wTemp -= 1;
                    wTemp = max(1,(int)wTemp);
                    break;
                case SB_THUMBPOSITION:
                    wTemp = LOWORD(lParam);
                    break;
            }
            SetScrollPos(GetDlgItem(hDlg,ID_SPEED),SB_CTL,wTemp,TRUE);
            SendDlgItemMessage(hDlg,ID_TEXTWINDOW,PWM_NEWSPEED,wTemp,0l);
            break;

        case WM_MEASUREITEM:
            ((LPMEASUREITEMSTRUCT)lParam)->itemHeight = 12;
            return TRUE;

        case WM_DRAWITEM:
            rc    = ((LPDRAWITEMSTRUCT)lParam)->rcItem;

            if (((LPDRAWITEMSTRUCT)lParam)->itemState & ODS_SELECTED)
            {
                FrameR(((LPDRAWITEMSTRUCT)lParam)->hDC,&rc,RGB(0,0,0),2);
                InflateRect(&rc,-1,-1);
                FrameR(((LPDRAWITEMSTRUCT)lParam)->hDC,&rc,RGB(255,255,255),2);
                InflateRect(&rc,-1,-1);
            }
            FillR(((LPDRAWITEMSTRUCT)lParam)->hDC,&rc,PALETTEINDEX
                (((LPDRAWITEMSTRUCT)lParam)->itemID));
            return TRUE;

        case WM_COMMAND:
            switch(wParam)
            {
                case ID_MARQUEETEXT:
                    if(HIWORD(lParam) == EN_UPDATE)
                    {
                        GetDlgItemText(hDlg,ID_MARQUEETEXT,szBuffer,BUFFER_LEN);
                        SetDlgItemText(hDlg,ID_TEXTWINDOW,szBuffer);
                    }
                    break;

                case ID_PASSWORDPROTECT:
                    fPasswordProtected ^= 1;
                    CheckDlgButton(hDlg, wParam, fPasswordProtected);
                    EnableWindow(hSetPassword, fPasswordProtected);
                    break;

                case ID_CENTERED:
                case ID_RANDOM:
                    fMode=(wParam!=ID_CENTERED);
                    SendDlgItemMessage(hDlg,ID_TEXTWINDOW,PWM_NEWPOSITION,fMode,0l);
                    CheckRadioButton(hDlg,ID_CENTERED,ID_RANDOM,wParam);
                    break;

                case ID_FORMATTEXT:
                    hDC = GetDC(hDlg);
                    lpfp=MakeProcInstance((FARPROC)ChooseFontHookProc, hMainInstance);
                    if (lpfp)
                    {
                        chfChooseFont.lStructSize = sizeof (CHOOSEFONT);
                        chfChooseFont.hwndOwner = hDlg;
                        chfChooseFont.hDC = hDC;
                        chfChooseFont.lpLogFont = &lfFont;
                        chfChooseFont.Flags = CF_SCREENFONTS | CF_INITTOLOGFONTSTRUCT |
                                              CF_EFFECTS | CF_SHOWHELP | CF_ENABLEHOOK;
                        chfChooseFont.rgbColors = dwTColor;
                        chfChooseFont.lCustData = 0L;
                        chfChooseFont.lpfnHook = lpfp;
                        chfChooseFont.lpTemplateName = (LPSTR)NULL;
                        chfChooseFont.hInstance = (HANDLE) NULL;
                        chfChooseFont.lpszStyle = (LPSTR) NULL;
                        chfChooseFont.nFontType = SCREEN_FONTTYPE;
                        chfChooseFont.nSizeMin = 0;
                        chfChooseFont.nSizeMax = 0;
                        if (ChooseFont(&chfChooseFont))
                        {
                            strcpy(szFaceName, lfFont.lfFaceName);
                            wSize=lfFont.lfHeight;
                            dwTColor=chfChooseFont.rgbColors;
                            fStrikeOut=(lfFont.lfStrikeOut)?(char)'1':(char)'0';
                            fUnderline=(lfFont.lfUnderline)?(char)'1':(char)'0';
                            fItalic   =(lfFont.lfItalic)   ?(char)'1':(char)'0';
                            fBold     =(lfFont.lfWeight==FW_NORMAL)?(char)'0':(char)'1';
                            bCharSet  =lfFont.lfCharSet;
                        
                            if (hfontMessage)
                               DeleteObject(hfontMessage);
                        
                            hfontMessage = CreateFontIndirect((LPLOGFONT)&lfFont);
                        
                            SendDlgItemMessage(hDlg,ID_TEXTWINDOW,PWM_NEWPOSITION,fMode,0l);
                            InvalidateRect(GetDlgItem(hDlg,ID_TEXTWINDOW),NULL,TRUE);
                        }
                        FreeProcInstance(lpfp);
                    }
                    ReleaseDC(hDlg, hDC);
                    break;

                case ID_BGROUNDCOLOR:
                    if(HIWORD(lParam) == CBN_SELCHANGE)
                    {
                        wTemp = (WORD)SendDlgItemMessage(hDlg,wParam,
                            CB_GETCURSEL,0,0l);
                        hPal = GetStockObject(DEFAULT_PALETTE);
                        GetPaletteEntries(hPal,wTemp,1,
                            (LPPALETTEENTRY)(LPDWORD)&dwBColor);
                        InvalidateRect(GetDlgItem(hDlg,ID_TEXTWINDOW),NULL,TRUE);
                    }
                    break;

                case IDOK:
                    wsprintf(szBuffer, "%d", fPasswordProtected);
                    WritePrivateProfileString(szAppName, szIsPassword, szBuffer, szIniFile);
                    GetWindowText(GetDlgItem(hDlg,ID_MARQUEETEXT),szBuffer,BUFFER_LEN);
                    WritePrivateProfileString(szAppName,szTextName,szBuffer, szIniFile);

                    WritePrivateProfileString(szAppName,szFontName,szFaceName, szIniFile);

                    // wSize is in logical units... we want to save as point size.
                    hDC=GetDC(hDlg);
                    wSize=MulDiv(-wSize, 72, GetDeviceCaps(hDC, LOGPIXELSY));
                    wsprintf(szBuffer, "%d", wSize);
                    WritePrivateProfileString(szAppName,szSizeName, szBuffer, szIniFile);
                    ReleaseDC(hDlg, hDC);

                    hPal = GetStockObject(DEFAULT_PALETTE);
                    wTemp = (WORD)SendDlgItemMessage(hDlg,ID_BGROUNDCOLOR,CB_GETCURSEL,
                        0,0l);
                    GetPaletteEntries(hPal,wTemp,1,
                        (LPPALETTEENTRY)(LPDWORD)&dwBColor);
                    wsprintf(szBuffer,"%d %d %d",GetRValue(dwBColor),
                        GetGValue(dwBColor),GetBValue(dwBColor));
                    WritePrivateProfileString(szAppName,szBColorName,szBuffer, szIniFile);

                    wsprintf(szBuffer,"%d %d %d",GetRValue(dwTColor),
                        GetGValue(dwTColor),GetBValue(dwTColor));
                    WritePrivateProfileString(szAppName,szTColorName,szBuffer, szIniFile);

                    wTemp = GetScrollPos(GetDlgItem(hDlg,ID_SPEED),SB_CTL);
                    wsprintf(szBuffer,"%d",wTemp);
                    WritePrivateProfileString(szAppName,szSpeedName,szBuffer, szIniFile);

                    szBuffer[UNDERLINE]=fUnderline;
                    szBuffer[STRIKEOUT]=fStrikeOut;
                    szBuffer[ITALIC]=fItalic;
                    szBuffer[MODE]=(fMode?(char)'1':(char)'0');
                    szBuffer[BOLD]=fBold;
                    szBuffer[NATTRIBUTES]='\0';
                    WritePrivateProfileString(szAppName,szAttributes,szBuffer,szIniFile);

                    wsprintf(szBuffer, "%i", (int)bCharSet);
                    WritePrivateProfileString(szAppName,szCharSetName,szBuffer,szIniFile);

                case IDCANCEL:
                    if (hfontMessage)
                        DeleteObject(hfontMessage);
                    if (fHelpActive)
                        WinHelp(hDlg, szHelpFile, HELP_QUIT, NULL);
                    EndDialog(hDlg,wParam == IDOK);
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
                    fHelpActive=WinHelp(hDlg, szHelpFile, HELP_CONTEXT, IDH_DLG_MARQUE);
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

//***************************************************************************

BOOL FAR PASCAL ChooseFontHookProc(hDlg, msg, wParam, lParam)
HWND hDlg;
WORD msg, wParam;
LONG lParam;
{
    switch(msg)
    {
        case WM_INITDIALOG:
            ShowWindow(hDlg, SW_SHOWNORMAL);    // bug #12820
            SetWindowText(hDlg, szFormatText);
            break;
        case WM_COMMAND:
            if (wParam==pshHelp)           // help button from common dialog...
            {
                fHelpActive=WinHelp(hDlg, szHelpFile, HELP_CONTEXT, IDH_DLG_MARQUEE_FONT);
                if (!fHelpActive)
                    MessageBox(hDlg, szNoHelpMemory, szName, MB_OK);
                break;
            }
            else
                return (FALSE);
            break;
    }
    return (FALSE);
}

//***************************************************************************

/* This procedure is called right before the dialog box above is created in
    order to register any child windows that are custom controls.  If no
    custom controls need to be registered, then simply return TRUE as in this
    case.  Otherwise, register the child controls however is convenient... */

BOOL                RegisterDialogClasses       ( hInst )
HANDLE              hInst;
{
WNDCLASS            wc;

    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = ShowTextProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hInst;
    wc.hIcon = NULL;
    wc.hCursor = LoadCursor(NULL,IDC_ARROW);
    wc.hbrBackground = GetStockObject(WHITE_BRUSH);
    wc.lpszMenuName = NULL;
    wc.lpszClassName = szShowTextName;

    return RegisterClass(&wc);
}

//***************************************************************************

int FAR PASCAL GetHeightFromPointSize(int szPoints)
{
	HDC hdc;
	int height;

	hdc = GetDC(NULL);
	height = MulDiv(-szPoints, GetDeviceCaps(hdc, LOGPIXELSY), 72);
	ReleaseDC(NULL, hdc);

	return height;
}

void NEAR PASCAL PatB(HDC hdc,int x,int y,int dx,int dy, DWORD rgb)
{
    RECT    rc;
            GetAttributes();

    SetBkColor(hdc,rgb);
    rc.left   = x;
    rc.top    = y;
    rc.right  = x + dx;
    rc.bottom = y + dy;

    ExtTextOut(hdc,0,0,ETO_OPAQUE,&rc,NULL,0,NULL);
}

void NEAR PASCAL FillR(HDC hdc, LPRECT prc, DWORD rgb)
{
    SetBkColor(hdc,rgb);
    ExtTextOut(hdc,0,0,ETO_OPAQUE,prc,NULL,0,NULL);
}

void NEAR PASCAL FrameR(HDC hdc, LPRECT prc, DWORD rgb, int iFrame)
{
    int     dx,dy;

    dx = prc->right  - prc->left;
    dy = prc->bottom - prc->top - 2*iFrame;

    PatB(hdc, prc->left, prc->top,          dx,iFrame,   rgb);
    PatB(hdc, prc->left, prc->bottom-iFrame,dx,iFrame,   rgb);

    PatB(hdc, prc->left,          prc->top+iFrame, iFrame,dy, rgb);
    PatB(hdc, prc->right-iFrame,  prc->top+iFrame, iFrame,dy, rgb);
}

void PASCAL         srand       ( dwSeed )
DWORD               dwSeed;
{
    dwRand = dwSeed;
}

WORD PASCAL         rand        ( void )
{
    dwRand = dwRand * 214013L + 2531011L;
    return (WORD)((dwRand >> 16) & 0xffff);
}

LONG FAR PASCAL     ShowTextProc    ( hWnd, message, wParam, lParam )
HWND            hWnd;
unsigned        message;
WORD            wParam;
LONG            lParam;
{
PAINTSTRUCT     ps;
RECT            rc;
char            ach[180];
int             len;
static DWORD    dwExt;
HFONT           hfontT;
HBRUSH          hbrTemp;
static WORD     wTimer;
static WORD     wCount;
static WORD     wInc;
static WORD     wStep;
static WORD     wHeight;
HDC             hDC;

    switch (message)
    {
        case WM_CREATE:
            GetClientRect(hWnd,&rc);
            if(wTimer = SetTimer(hWnd,1,1,NULL))
                wCount = rc.right;
            else
                wCount = 0;
            wStep = DEF_SPEED;
            hDC = GetDC(NULL);
            dwExt = GetTextExtent(hDC, "T", 1);
            wHeight = (int)((rc.bottom-rc.top)-(int)HIWORD(dwExt))/2;
            ReleaseDC(NULL, hDC);
            break;
        case WM_TIMER:
            InvalidateRect(hWnd,NULL,FALSE);
            break;
        case WM_DESTROY:
            KillTimer(hWnd,wTimer);
            break;
        case WM_SETTEXT:
            DefWindowProc(hWnd, message, wParam, lParam);
            InvalidateRect(hWnd,NULL,FALSE);
        case WM_PAINT:
            BeginPaint(hWnd, &ps);
            wInc += wStep;
            if(wInc >= DIV_SPEED)
            {
                wCount -= ((wInc/DIV_SPEED)+1);
                wInc = wInc%DIV_SPEED;
                len = GetWindowText(hWnd,ach,sizeof(ach));
                if(hfontMessage)
                    hfontT = SelectObject(ps.hdc,hfontMessage);
                else
                    hfontT = NULL;
                dwExt = GetTextExtent(ps.hdc,(LPSTR)ach,len);
                GetClientRect(hWnd,&rc);
                if(((int)wCount + (int)LOWORD(dwExt)) < 0)
                {
                    wCount = rc.right;
                    if(fMode)
                        wHeight = ZRAND(((rc.bottom-rc.top)-(HIWORD(dwExt)/4)));
                    else
                        wHeight = (int)((rc.bottom-rc.top)-(int)HIWORD(dwExt))/2;
                }
                SetBkColor(ps.hdc,dwBColor);
                SetTextColor(ps.hdc,dwTColor);
                ExtTextOut(ps.hdc,wCount,wHeight,ETO_OPAQUE,(LPRECT)&rc,
                    (LPSTR)ach,len,NULL);
                if(hfontT)
                    SelectObject(ps.hdc,hfontT);
            }
            EndPaint(hWnd, &ps);
            return 0L;
        case WM_ERASEBKGND:
            hbrTemp = CreateSolidBrush(dwBColor);
            GetClientRect(hWnd,&rc);
            FillRect(wParam,&rc,hbrTemp);
            DeleteObject(hbrTemp);
            return 0l;
        default:
          if (message==PWM_NEWSPEED)
          {
            wStep = wParam;
            break;
          }
          if (message==PWM_NEWPOSITION)
          {
            GetClientRect(hWnd,&rc);
            if(fMode)
                wHeight = ZRAND(((rc.bottom-rc.top)-(HIWORD(dwExt)/4)));
            else
                wHeight = (int)((rc.bottom-rc.top)-(int)HIWORD(dwExt))/2;
            InvalidateRect(hWnd,NULL,TRUE);
            break;
          }
    }
    return DefWindowProc(hWnd, message, wParam, lParam);
}

DWORD NEAR PASCAL GetProfileRgb(LPSTR szApp,LPSTR szItem,DWORD rgb)
{
char    buf[80];
LPSTR   pch;
WORD r,g,b;

    GetPrivateProfileString(szApp, szItem, "", (LPSTR)buf,sizeof(buf), szIniFile);

    if (*buf)
    {
        pch = (LPSTR)buf;
        r = AtoI(pch);
        while (*pch && *pch != ' ') pch++;
        while (*pch && *pch == ' ') pch++;
        g = AtoI(pch);
        while (*pch && *pch != ' ') pch++;
        while (*pch && *pch == ' ') pch++;
        b = AtoI(pch);

        return RGB(r,g,b);
    }
    else
    {
        return rgb;
    }
}

WORD            AtoI        ( lpszConvert )
LPSTR           lpszConvert;
{
WORD            wReturn = 0;

    while(*lpszConvert >= '0' && *lpszConvert <= '9')
    {
        wReturn = wReturn*10 + (WORD)(*lpszConvert - '0');
        lpszConvert++;
    }
    return wReturn;
}

void PASCAL GetAttributes(void)
{
char szBuffer[NATTRIBUTES+1];

    GetPrivateProfileString(szAppName,szAttributes,"00000",szBuffer,
                            NATTRIBUTES+1,szIniFile);

    fUnderline=szBuffer[UNDERLINE];
    fStrikeOut=szBuffer[STRIKEOUT];
    fItalic=szBuffer[ITALIC];
    fMode=(szBuffer[MODE]=='1');
    fBold=szBuffer[BOLD];
}
