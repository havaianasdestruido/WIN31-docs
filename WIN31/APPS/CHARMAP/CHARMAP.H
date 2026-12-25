#include "cmdlg.h"

/* Type definitions. */

#define UCHAR unsigned char

typedef struct tagSYCM
  {
    int dxpBox;
    int dypBox;
    int dxpCM;
    int dypCM;
    int xpCh;
    int ypCh;
    int dxpMag;
    int dypMag;
    int xpMagCurr;
    int ypMagCurr;
    int ypDest;
    int xpCM;
    int ypCM;

    BOOL fHasFocus;
    BOOL fFocusState;
    BOOL fMouseDn;
    BOOL fCursorOff;
    UCHAR chCurr;
    HFONT hFontMag;
    HFONT hFont;
    HDC hdcMag;
    HBITMAP hbmMag;
    int rgdxp[255];
  } SYCM;
typedef SYCM *PSYCM;

typedef struct tagITEMDATA
  {
    short FontType;
    BYTE CharSet;
    BYTE PitchAndFamily;
  } ITEMDATA;


/* Function declarations. */

BOOL InitApplication(HANDLE);
BOOL InitInstance(HANDLE, int);
long FAR PASCAL CharMapWndProc(HWND, UINT, WPARAM, LPARAM);
long FAR PASCAL CharGridWndProc(HWND, UINT, WPARAM, LPARAM);
int ChFromSymLParam(PSYCM, long);
void DrawSymChOutlineHwnd(PSYCM, HWND, UCHAR, BOOL, BOOL);
void RecalcCharMap(HWND, PSYCM, int, BOOL);
void DrawSymbolMap(PSYCM, HDC);
void DrawSymbolGrid(PSYCM, HDC);
void DrawSymbolChars(PSYCM, HDC);
void DrawSymChOutline(PSYCM, HDC, UCHAR, BOOL, BOOL);
void MoveSymbolSel(PSYCM, UCHAR);
void RestoreSymMag(PSYCM);
int FAR PASCAL FontLoadProc(LPLOGFONT, LPTEXTMETRIC, short, LPSTR);
HANDLE GetEditText(HWND);
void CopyString(HWND);
void SendRTFToClip(HWND, LPSTR);
int PointsToHeight(int);
void UpdateKeystrokeText(HDC, UCHAR, BOOL);
void PaintStatusLine(HDC, BOOL, BOOL);
BOOL UpdateHelpText(LPMSG, HWND);
int KeyboardVKeyFromChar(UCHAR);
BOOL DrawFamilyComboItem(LPDRAWITEMSTRUCT);
HBITMAP LoadBitmaps(int);
void DoHelp(HWND, BOOL);
void SaveCurrentFont(HWND);
int SelectInitialFont(HWND);
void ExitMagnify(HWND, PSYCM);
