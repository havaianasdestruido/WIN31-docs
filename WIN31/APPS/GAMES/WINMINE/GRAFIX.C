/*************/
/* grafwin.c */
/*************/

#define _WINDOWS
#include <WINDOWS.H>

#include "main.h"
#include "res.h"
#include "grafix.h"
#include "rtns.h"
#include "sound.h"
#include "pref.h"

HDC hMemDC = 0;
HANDLE hOldBmp = 0;
extern HWND   hwndMain;

HANDLE rgOld = NULL;
int rgDibOff[iBlkMax];
int rgDibLedOff[iLedMax];
int rgDibButton[iButtonMax];

LPSTR  lpDibBlks;
LPSTR  lpDibLed;
LPSTR  lpDibButton;

HANDLE hResBlks;
HANDLE hResLed;
HANDLE hResButton;

HPEN hGrayPen = NULL;

extern int dypCaption;
extern int dypMenu;
extern int dypBorder; 
extern int dxpBorder;


/*** External Data ***/

extern HWND   hWndMain;
extern HANDLE hInst;

extern PREF   Preferences;
extern char   rgBlk[cBlkMax];

extern int dxWindow;
extern int dyWindow;
extern int fStatus;

extern int cSec;
extern int cBombLeft;
extern int cBoxVisit;
extern int xBoxMac;
extern int yBoxMac;

extern int iButtonCur;

extern BOOL fEGA;

#define SetDibClr(lpDib,iclr,co) \
	(((DWORD) (((LPBITMAPINFO) lpDib)->bmiColors[iclr].rgbBlue)) = co)

#define coLiteGrey 0x00808080
#define coDarkGrey 0x00404040




/****** F I N I T  L O C A L ******/

BOOL FInitLocal(void)
{
  HDC hDC = GetDC(hwndMain);

  hMemDC = CreateCompatibleDC(hDC);
  ReleaseDC(hwndMain, hDC);
  if (!hMemDC)
      return fFalse;

	if (!FLoadBitmaps())
		return fFalse;

	ClearField();

	return fTrue;
}



HANDLE HFindBitmap(int id)
{
	return FindResource(hInst, MAKEINTRESOURCE(id+(!Preferences.fColor)), RT_BITMAP);
}

int CbBitmap(int x, int y)
{
	x *= (Preferences.fColor ? 4 : 1);		/* Convert pixels to bits */
	return (y * ( ((x+31) >> 5) << 2));		/* Bytes on 32 byte boundary */
}


/****** F L O A D  B I T M A P S ******/

BOOL FLoadBitmaps(void)
{
	HANDLE hResInfo;
	REGISTER int i;
	int cbDibHeader;
	int cb;
        HDC hDC;

	hResInfo   = HFindBitmap(ID_BMP_BLOCKS);
	hResBlks   = LoadResource(hInst, hResInfo);

	hResInfo   = HFindBitmap(ID_BMP_LED);
	hResLed    = LoadResource(hInst, hResInfo);

	hResInfo   = HFindBitmap(ID_BMP_BUTTON);
	hResButton = LoadResource(hInst, hResInfo);

	if (hResBlks == NULL || hResLed == NULL || hResButton == NULL)
		return fFalse;

	lpDibBlks  = LockResource(hResBlks);
	lpDibLed   = LockResource(hResLed);
	lpDibButton= LockResource(hResButton);

	if (!Preferences.fColor)
		hGrayPen = GetStockObject(BLACK_PEN);
	else if (fEGA)
		{
		SetDibClr(lpDibBlks,   8, coLiteGrey);
		SetDibClr(lpDibButton, 8, coLiteGrey);

		SetDibClr(lpDibBlks,   7, coDarkGrey);
		SetDibClr(lpDibButton, 7, coDarkGrey);

		hGrayPen = CreatePen(PS_SOLID, 1, RGB(64, 64, 64));
		}
	else
		hGrayPen = CreatePen(PS_SOLID, 1, RGB(128, 128, 128));

	cbDibHeader = sizeof(BITMAPINFOHEADER) + (Preferences.fColor ? 16*4 : 2*4);

	cb = CbBitmap(dxBlk, dyBlk);
        hDC = GetDC(hwndMain);
	rgOld = rgDibOff[0];
        rgDibOff[0] = CreateDIBitmap(hDC,
                         (LPBITMAPINFOHEADER)(&((LPBITMAPINFO) lpDibBlks)->bmiHeader),
                                         CBM_INIT,
                                         lpDibBlks + cbDibHeader,
		                         (LPBITMAPINFO) lpDibBlks,
                                         DIB_RGB_COLORS);
        ReleaseDC(hwndMain, hDC);
	cb = CbBitmap(dxLed, dyLed);
	for (i = 0 ; i < iLedMax; i++)
		rgDibLedOff[i] = cbDibHeader + (i * cb);

	cb = CbBitmap(dxButton, dyButton);
	for (i = 0 ; i < iButtonMax; i++)
		rgDibButton[i] = cbDibHeader + (i * cb);

	if (!hOldBmp)
		hOldBmp = SelectObject(hMemDC, rgDibOff[0]);
	else
		SelectObject(hMemDC, rgDibOff[0]);
	if (rgOld)
		DeleteObject(rgOld);

	return fTrue;
}

void FreeBitmaps(void)
{
	DeleteObject(rgDibOff[0]);
	if (hGrayPen != NULL)
		DeleteObject(hGrayPen);

	UnlockResource(hResBlks);
	UnlockResource(hResLed);
	UnlockResource(hResButton);
}


/****** C L E A N  U P ******/

void CleanUp(void)
{
  SelectObject(hMemDC, hOldBmp);
  DeleteDC(hMemDC);
	FreeBitmaps();
	EndTunes();
}



/****** D R A W  B L K ******/

void DisplayBlk(int x, int y)
{
	HDC hDC = GetDC(hWndMain);

  BitBlt(hDC, (x<<4)+(dxGridOff-dxBlk), (y<<4)+(dyGridOff-dyBlk), dxBlk, dyBlk,
         hMemDC, 0, (15 - iBLK(x,y)) * dyBlk, SRCCOPY);
	ReleaseDC(hWndMain, hDC);
}


/****** D R A W  G R I D ******/

void DrawGrid(HDC hDC)
{
		REGISTER	int   x;
		REGISTER	int   y;
		int dx;
		int dy;

		dy = dyGridOff;

		for (y=1; y <= yBoxMac; y++, dy += dyBlk)
			{
			dx = dxGridOff;
			for (x=1; x <= xBoxMac; x++, dx += dxBlk)
				{
  BitBlt(hDC, dx, dy, dxBlk, dyBlk,
         hMemDC, 0, (15 - iBLK(x,y)) * dyBlk, SRCCOPY);
				}
			}
}

void DisplayGrid(void)
{
	HDC hDC = GetDC(hWndMain);
	DrawGrid(hDC);
	ReleaseDC(hWndMain, hDC);
}


/****** D R A W  L E D ******/

void DrawLed(HDC hDC, int x, int iLed)
{
	SetDIBitsToDevice(hDC, x, dyTopLed, dxLed, dyLed, 0, 0, 0, dyLed,
		lpDibLed + rgDibLedOff[iLed], (LPBITMAPINFO) lpDibLed, DIB_RGB_COLORS);
}


/****** D R A W  B O M B  C O U N T ******/

void DrawBombCount(HDC hDC)
{
	int iLed;
	int cBombs;

	if (cBombLeft < 0)
		{
		iLed = iLedNegative;
		cBombs = (-cBombLeft) % 100;
		}
	else
		{
		iLed = cBombLeft / 100;
		cBombs = cBombLeft % 100;
		}

	DrawLed(hDC, dxLeftBomb, iLed);
	DrawLed(hDC, dxLeftBomb+dxLed, cBombs/10);
	DrawLed(hDC, dxLeftBomb+dxLed+dxLed, cBombs % 10);
}

void DisplayBombCount(void)
{
	HDC hDC = GetDC(hWndMain);
	DrawBombCount(hDC);
	ReleaseDC(hWndMain, hDC);
}


/****** D R A W  T I M E ******/

void DrawTime(HDC hDC)
{
	int iLed = cSec;

	DrawLed(hDC, dxWindow-(dxRightTime+3*dxLed+dxpBorder), iLed/100);	/* OverFlow ? */
	DrawLed(hDC, dxWindow-(dxRightTime+2*dxLed+dxpBorder),(iLed %= 100)/10 );
	DrawLed(hDC, dxWindow-(dxRightTime+  dxLed+dxpBorder), iLed % 10);
}

void DisplayTime(void)
{
	HDC hDC = GetDC(hWndMain);
	DrawTime(hDC);
	ReleaseDC(hWndMain, hDC);
}


/****** D R A W  B U T T O N ******/

void DrawButton(HDC hDC, int iButton)
{
	SetDIBitsToDevice(hDC, (dxWindow-dxButton)>>1, dyTopLed, dxButton, dyButton, 0, 0, 0, dyButton,
		lpDibButton + rgDibButton[iButton], (LPBITMAPINFO) lpDibButton, DIB_RGB_COLORS);
}

void DisplayButton(int iButton)
{
	HDC hDC = GetDC(hWndMain);
	DrawButton(hDC, iButton);
	ReleaseDC(hWndMain, hDC);
}



/****** S E T  T H E  P E N ******/

void SetThePen(HDC hDC, int fNormal)
{
	if (fNormal & 1)
		SetROP2(hDC, R2_WHITE);
	else
		{
		SetROP2(hDC, R2_COPYPEN);
		SelectObject(hDC, hGrayPen);
		}
}


/****** D R A W  B O R D E R ******/

/* 0 - white, gray
   1 - gray,  white
	2 - white, white
	3 - grey,  grey
*/

void DrawBorder(HDC hDC, int x1, int y1, int x2, int y2, int width, int fNormal)
{
	int i = 0;

	SetThePen(hDC, fNormal);

	while (i++ < width)
		{
		MoveTo(hDC, x1, --y2);
		LineTo(hDC, x1++, y1);
		LineTo(hDC, x2--, y1++);
		}

	if (fNormal < 2)
		SetThePen(hDC, fNormal ^ 1);

	while (--i)
		{
		MoveTo(hDC, x1--,  ++y2);
		LineTo(hDC, ++x2, y2);
		LineTo(hDC, x2, --y1);
		}
}

void DrawBackground(HDC hDC)
{
	int x, y;
	
	DrawBorder(hDC, 0, 0, x = dxWindow-1, y = dyWindow-1, 3, 1);
	DrawBorder(hDC, dxGridOff-3, dyGridOff-3, x -= (dxRightSpace -3), y - (dyBottomSpace-3), 3, 0);
	DrawBorder(hDC, dxGridOff-3, dyTopSpace-3, x, dyTopLed+dyLed+(dyBottomSpace-6), 2, 0);

	DrawBorder(hDC, dxLeftBomb-1, dyTopLed-1, dxLeftBomb+dxLed*3, y=dyTopLed+dyLed, 1, 0);
	DrawBorder(hDC, x =dxWindow-(dxRightTime+3*dxLed+dxpBorder+1), dyTopLed-1, x+(dxLed*3+1), y, 1, 0);
	DrawBorder(hDC, x = ((dxWindow-dxButton)>>1)-1, dyTopLed-1, x+dxButton+1, dyTopLed+dyButton, 1, 2);
}


/****** D R A W  S C R E E N ******/

void DrawScreen(HDC hDC)
{
	DrawBackground(hDC);
	DrawBombCount(hDC);
	DrawButton(hDC, iButtonCur);
	DrawTime(hDC);
	DrawGrid(hDC);
}

void DisplayScreen(void)
{
	HDC hDC = GetDC(hWndMain);
	DrawScreen(hDC);
	ReleaseDC(hWndMain, hDC);
}

