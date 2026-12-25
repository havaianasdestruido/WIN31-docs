// Watson.c : The Watson Link for the About box for Microsoft Windows 3.1.
//
#include <windows.h>
#include "shell.h"
#include "shelldlg.h"
#include "mmsystem.h"

#define EAPI _far _pascal

void NEAR PASCAL Watson(HWND hwndDlg);
LONG EAPI WCI(HWND hWnd, unsigned uMsg, WORD wParam, LONG lParam);


//#define WATSONWAVE

#ifdef WATSON
static FARPROC lpRealWCI = 0L;
static FARPROC lpWCI = 0L;

static HANDLE hStrBlock = NULL;
static LPSTR lpStrBlock = NULL;
#ifdef WATSONWAVE
static HANDLE hWavBlock = NULL;
static LPSTR lpWavBlock = NULL;
#endif
#endif WATSON


/* Watson:
 * Call Watson once upon SHELL.DLL's About Box's INITDIALOG with the
 * hwndDlg argument.  From that point on, this module does all the work.
 */
void NEAR PASCAL Watson(HWND hwndDlg)
{
#ifdef WATSON
	HANDLE hFind;
	LPSTR lpWalk;

	// The lpWCI is non-NULL while any About box is open.
	// Don't subclass if we've already done so.  This avoids multiple
	// About boxes opening simultaneously (with shared data segments).
	//
	if (lpWCI)
		return;

	// Subclass the dialog window so WCI can do its detection.
	//
	lpRealWCI = (FARPROC)(LONG)GetWindowLong(hwndDlg, GWL_WNDPROC);
	lpWCI = (FARPROC)MakeProcInstance((FARPROC)WCI, hInstance);
	SetWindowLong(hwndDlg, GWL_WNDPROC, (LONG)(FARPROC)lpWCI);

	// Load and lock the string block, and subdue it.
	// Note the check for a subdued first byte; the block may have
	// been previously subdued and had not yet been discarded.
	//
	hFind = FindResource(hInstance, MAKEINTRESOURCE(9999), RT_RCDATA);
	hStrBlock = LoadResource(hInstance, hFind);
	lpStrBlock = LockResource(hStrBlock);
	if (lpStrBlock && (*(lpStrBlock+2) & (char)0x80))
	{
		for (lpWalk = lpStrBlock; *(LPWORD)lpWalk != (WORD)0x0000; lpWalk++)
		{
			if (!(*lpWalk))
			{
				lpWalk += 2;
			}
			if (*lpWalk != (char)0x00)
				*lpWalk ^= (char)0x99;
		}
	}

#ifdef WATSONWAVE
	// Load and lock the sound wave block.
	//
	hFind = FindResource(hInstance, MAKEINTRESOURCE(9996), "WBLK");
	hWavBlock = LoadResource(hInstance, hFind);
	lpWavBlock = LockResource(hWavBlock);
#endif

#endif
}


#ifdef WATSON
/* GetStrBlock:
 * This routine searches the StrBlock for a string with the given word ID.
 * Returns NULL if the string is not found.
 */
LPSTR NEAR _fastcall GetStrBlock(WORD wId)
{
	LPSTR lpWalk;

	if (!lpStrBlock)
		return NULL;

	for (lpWalk = lpStrBlock; *(LPWORD)lpWalk != (WORD)0x0000; lpWalk++)
		if (*(LPWORD)lpWalk == wId)
			return lpWalk+2;

	return NULL;
}

#ifdef WATSONWAVE
BOOL NEAR PASCAL MySoundPlaySound(LPCSTR lpszSoundName, UINT uFlags)
{
	static HMODULE hModule = NULL;
	BOOL (WINAPI* lpfn)(LPCSTR, UINT);
	if (hModule < 32)
		hModule = LoadLibrary("MMSYSTEM.DLL");
	if (hModule >= 32)
	{
		lpfn = GetProcAddress(hModule, MAKEINTRESOURCE(2));
		if (lpfn)
			return (*lpfn)(lpszSoundName, uFlags);
	}
	return FALSE;
}
#endif
#endif


/* WCI:
 * The subclassed dialog window's window proc.  This just keeps track of the
 * tickling that goes on, and starts the effects as required.
 */
LONG EAPI WCI(HWND hWnd, unsigned uMsg, WORD wParam, LONG lParam)
{
#ifdef WATSON
	static int nTickled = 0;
#ifdef WATSONWAVE
	static int nWave = 0;
#endif
	static BOOL bTickled = FALSE;
	static BOOL bTimer = FALSE;
	static HDC hMemDC = NULL;
	static HDC hWorkDC = NULL;
	static HBITMAP hMemBmp = NULL;
	static HFONT hWorkFont = NULL;
	static HBITMAP hWorkBmp = NULL;
	static POINT pt;
	LONG lRet;
	HDC hDlgDC;
	RECT rc;

	switch (uMsg)
	{
	// We're being tickled.  Only advance tickle counter if we haven't
	// been tickled since the dialog opened.  Set up the effect for this
	// tickle.
	//
	case WM_LBUTTONDBLCLK:
		GetWindowRect(GetDlgItem(hWnd, IDD_USERNAME),
			      &rc);
		pt.x = rc.left; pt.y = rc.top;
		ScreenToClient(hWnd, &pt);

		if (!bTickled &&
		    (wParam & (MK_CONTROL | MK_SHIFT)) ==
		              (MK_CONTROL | MK_SHIFT) &&
		    (int)HIWORD(lParam) < pt.y &&
		    (int)LOWORD(lParam) < pt.x)
		{
			nTickled = nTickled % 3 + 1; // 1, 2, 3, 1, ...

			if (nTickled == 2 || nTickled == 3)
			{
				static WORD wIds[] =
				{ 	9999, 9998, 9997, IDD_CONFIG,
					IDD_CONVTITLE, IDD_CONVENTIONAL,
					IDD_EMSTEXT, IDD_EMSFREE,
					IDD_SDTEXT, IDD_SDUSING,
					0xFFFF,
					IDD_USERNAME, IDD_COMPANYNAME,
					IDD_SERIALNUM,
					0xFFFF,
				};
				int i;

				bTimer = SetTimer(hWnd, 1,
						  (nTickled==2)? 100 : 30,
						  NULL);
				hDlgDC = GetDC(hWnd);
				hMemDC = CreateCompatibleDC(hDlgDC);
				hMemBmp = LoadBitmap(hInstance,
					MAKEINTRESOURCE(9995+nTickled));
				SelectObject(hMemDC, hMemBmp);

				for (i = 0; wIds[i] != 0xFFFF; i++)
					ShowWindow(GetDlgItem(hWnd, wIds[i]),
						   SW_HIDE);
				if (nTickled == 2)
				{
					SetDlgItemText(hWnd, IDD_USERNAME,
						       GetStrBlock(0x0100));
					SetDlgItemText(hWnd, IDD_COMPANYNAME,
						       GetStrBlock(0x0200));
					SetDlgItemText(hWnd, IDD_SERIALNUM,
						       GetStrBlock(0x0300));
				}
				else
				{
					for (i++; wIds[i] != 0xFFFF; i++)
						ShowWindow(GetDlgItem(hWnd,
							wIds[i]), SW_HIDE);

					BitBlt(hMemDC, 15, 6, 23, 22, hMemDC,
					       77+(LOWORD(GetTickCount())%4)*24, 6,
					       SRCCOPY);
					BitBlt(hMemDC, 77, 6, 96, 22, hMemDC,
					       77, 30, SRCCOPY);

					BitBlt(hDlgDC, pt.x, pt.y,
					       181, 75, hMemDC,
					       0, 0, SRCCOPY);
					hWorkDC = CreateCompatibleDC(hDlgDC);
					hWorkBmp =
						CreateCompatibleBitmap(
							hDlgDC, 181, 75);
					SelectObject(hWorkDC, hWorkBmp);

					hWorkFont = CreateFont(
						MulDiv(-8, GetDeviceCaps(hDlgDC, LOGPIXELSY), 72),
						0, 0, 0,
						FW_NORMAL,
						0, 0, 0, ANSI_CHARSET,
						OUT_DEFAULT_PRECIS,
						CLIP_DEFAULT_PRECIS,
						DEFAULT_QUALITY,
						VARIABLE_PITCH | FF_SWISS,
						NULL);
					SelectObject(hWorkDC, hWorkFont);

					SetBkMode(hWorkDC, TRANSPARENT);
					SetTextColor(hWorkDC, 0L);
					SetTextAlign(hWorkDC,
						TA_TOP | TA_CENTER |
						TA_NOUPDATECP);
				}
				ReleaseDC(hWnd, hDlgDC);
			}
			bTickled = TRUE;
		}
		goto Default;

	case WM_PAINT:
		lRet = CallWindowProc(lpRealWCI, hWnd, uMsg, wParam, lParam);
		if (nTickled == 3)
		{
			hDlgDC = GetDC(hWnd);
			BitBlt(hDlgDC, pt.x, pt.y, 181, 75, hMemDC,
			       0, 0, SRCCOPY);
			ReleaseDC(hWnd, hDlgDC);
		}
		return lRet;

	case WM_TIMER:
		{
			static WORD wTitle = 0;
			static int nFrame = 0;
			static int y = 0;

			hDlgDC = GetDC(hWnd);
			if (nTickled == 2)
			{
				nFrame = (nFrame+1) & 0x03;
				BitBlt(hDlgDC, pt.x-40, pt.y,
				       33, 32, hMemDC, nFrame*32, 0,
				       SRCCOPY);
				wTitle = 0xAAAA;
			}
			else
			{
				LPSTR lp, lpWalk;
				int yy;

				rc.left = 59; rc.right = 176;
				rc.top = (wTitle & 0x0100)? 30 : 5;
				rc.bottom = 67;
				BitBlt(hWorkDC, 59, rc.top,
				       117, 67-rc.top,
				       hMemDC, 59, rc.top, SRCCOPY);
				if (!(lp = GetStrBlock(wTitle)))
				{
					wTitle = 0x0400;
					y = 70;
					lp = GetStrBlock(wTitle);
#ifdef WATSONWAVE
					nWave = 1;
#endif
				}
				y--;
				yy = y;
				lpWalk = lp;
				do
				{
					do
					{
						lpWalk++;
					} while (*lpWalk && *lpWalk != '/');
					ExtTextOut(hWorkDC, 117, yy,
						   ETO_CLIPPED, &rc, lp,
						   lpWalk-lp, NULL);
					yy += 10; lp = lpWalk+1;
				} while (*lpWalk);
				if (yy < 26)
				{
					wTitle += 0x0100;
					if (!(wTitle & 0x0100))
						BitBlt(hWorkDC, 59, 5,
						       117, 62, hMemDC,
						       59, 5, SRCCOPY);
					y = 70;
				}
				BitBlt(hDlgDC, pt.x+59, pt.y+5,
				       117, 62, hWorkDC, 59, 5, SRCCOPY);
#ifdef WATSONWAVE
				if (nWave > 0 &&
				    MySoundPlaySound(NULL, SND_NOSTOP))
				{
					MySoundPlaySound(lpWavBlock,
						     SND_MEMORY |
						     SND_ASYNC |
						     SND_NODEFAULT);
					nWave++;
					if (nWave > 3)
						nWave = 0;
				}
#endif
			}
			ReleaseDC(hWnd, hDlgDC);
		}
		goto Default;

	// We're being destroyed.  Shut down the current effect and unhook!
	//
	case WM_NCDESTROY:
		{
			LONG defReturn;

			if (!bTickled)
				nTickled = 0;
			bTickled = FALSE;
			if (bTimer)
				KillTimer(hWnd, 1), bTimer = FALSE;
			if (hMemDC)
				DeleteDC(hMemDC), hMemDC = NULL;
			if (hMemBmp)
				DeleteObject(hMemBmp), hMemBmp = NULL;
			if (hWorkDC)
				DeleteDC(hWorkDC), hWorkDC = NULL;
			if (hWorkBmp)
				DeleteObject(hWorkBmp), hWorkBmp = NULL;
			if (lpStrBlock)
				UnlockResource(hStrBlock), lpStrBlock = NULL;
			if (hStrBlock)
				FreeResource(hStrBlock), hStrBlock = NULL;
#ifdef WATSONWAVE
			MySoundPlaySound(NULL, 0);
			if (lpWavBlock)
				UnlockResource(hWavBlock);
			if (hWavBlock)
				FreeResource(hWavBlock);
			hWavBlock = NULL;
			lpWavBlock = NULL;
#endif
			defReturn = CallWindowProc(lpRealWCI, hWnd,
						   uMsg, wParam, lParam);
			FreeProcInstance(lpWCI);
			lpWCI = 0L;
			return defReturn;
		}

	Default:
	default:
		return CallWindowProc(lpRealWCI, hWnd, uMsg, wParam, lParam);
	}
#endif
	return 0L;
}

