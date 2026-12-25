/* GDI hook apis */

DWORD API GetDCHook(HDC hDC, FARPROC FAR *lplpproc);
BOOL API SetDCHook(HDC hDC, FARPROC lpNewProc, DWORD data);
WORD API SetHookFlags(HDC hDC, WORD flags);
WORD API SetBoundsRect(HDC hDC, LPRECT lprcBounds, WORD flags);
WORD API GetBoundsRect(HDC hDC, LPRECT lprcBounds, WORD flags);

/* dc notification codes */

#define DCHR_INVALIDVISRGN 0x0001
#define DCHR_DELETE        0x0002

/* dc hook flags */

#define DCHF_INVALIDATEVISRGN 0x0001
#define DCHF_VALIDATEVISRGN   0x0002

/* dc bounds flags */

#define DCB_RESET       0x0001
#define DCB_ACCUMULATE  0x0002
#define DCB_SET         (DCB_RESET|DCB_ACCUMULATE)
#define DCB_ENABLE      0x0004
#define DCB_DISABLE     0x0008
#define DCB_WINDOWMGR   0x8000


WORD FAR SendDCNotify(HDC,WORD,DWORD);
VOID FAR SendInvalidVisRgn(HDC);

#define Notify(hDC,code,lParam) \
	{ \
	DCTYPE* pDC = (DCTYPE*)(*((char **)(hDC))); \
	if (pDC->lpNotifyProc) \
		SendDCNotify(hDC,code,lParam); \
	}

#define VNotify(hDC) \
	{  \
	DCTYPE* pDC = (DCTYPE*)(*((char **)(hDC))); \
	if (pDC->DCFlags & BadVisRgn) \
		SendInvalidVisRgn(hDC); \
	}
