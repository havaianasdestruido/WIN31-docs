---
title: "WinMain function reference · WIN31-docs"
description: "Main Window Procedure. Defined in WIN31/APPS/CALC/SCIMAIN.C lines 228 to 343 in the calc module of WIN31-docs. Signature int PASCAL WinMain (hInstance"
keywords: ["WinMain", "WinMain", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/winmain"
sidebar_label: "WinMain"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "WinMain function reference \u00b7 WIN31-docs", "name": "WinMain", "description": "Main Window Procedure. Defined in WIN31/APPS/CALC/SCIMAIN.C lines 228 to 343 in the calc module of WIN31-docs. Signature int PASCAL WinMain (hInstance", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/winmain", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "WinMain", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/winmain"}]}, {"@type": "SoftwareSourceCode", "name": "WinMain", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIMAIN.C#L228-L343"}]}`}</script>
</Head>

# `WinMain`

Main Window Procedure.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCIMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIMAIN.C#L228-L343) |
| Line range | 228–343 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `4afd064d8214d742…` |
| Symbol ID | `WinMain-d1543f73` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L412), lines 412–412

## Signature

```c
int PASCAL WinMain (hInstance, hPrevInstance, lpszCmdLine, nCmdShow) HANDLE hInstance, hPrevInstance; LPSTR lpszCmdLine; int nCmdShow;
```

## Full definition

```c
int PASCAL WinMain (hInstance, hPrevInstance, lpszCmdLine, nCmdShow)
    HANDLE         hInstance, hPrevInstance;
    LPSTR          lpszCmdLine;
    int            nCmdShow;
    {
    MSG            msg;
    WNDCLASS       wndclass;
    short          nx;
    char	   *psz;
    HDC 	   hDC;
    WORD	   cch=0, cchTotal=0;
    HANDLE	   hMem;
	 FARPROC lpSignalHandler ;


    nInitShowWindow = nCmdShow;
    /* Initialize the window class.                                       */
    if (!hPrevInstance)
        {
        wndclass.style          = NULL;
        wndclass.lpfnWndProc    = CalcWndProc;
        wndclass.cbClsExtra     = 0;
        wndclass.cbWndExtra     = DLGWINDOWEXTRA;
        wndclass.hInstance      = hInstance;
        wndclass.hIcon          = LoadIcon(hInstance, "SC");
        wndclass.hCursor        = LoadCursor (NULL, IDC_ARROW);
        wndclass.hbrBackground  = NULL;
        wndclass.lpszMenuName   = "SM";
        wndclass.lpszClassName  = szAppName;

        if (!RegisterClass(&wndclass) )
            return FALSE;
        }

    hInst=hInstance;

    /* Read strings for keys, errors, trig types, etc.			  */
    /* These will be copied from the resources to local memory.  A larger */
    /* than needed block is allocated first and then reallocated once we  */
    /* know how much is actually used.					  */


    hMem=LocalAlloc(LPTR, CCHSTRINGSMAX);
    psz=(char *)hMem;

    for (nx=0; nx < CSTRINGS; nx++)
	{
	cch=1+LoadString(hInstance, IDS_FIRSTKEY+nx, psz, CSTRMAX);
	cchTotal+=cch;
	rgpsz[nx]=psz;
	psz+=cch;
        }

    LocalReAlloc(hMem, cchTotal, LMEM_FIXED);


    /* This creates the Window.  InitSciCalc may change the size before   */
    /* ShowWindow is called.                                              */
    hgWnd=CreateDialog(hInst, "SC", 0, NULL);

    GetWindowRect(hgWnd, &rect);
    xLen=rect.right-rect.left;
    ySC=rect.bottom-rect.top;
    xSC=xLen;

    /* Get the size of the system font and initialize variables used in   */
    /* device<->logical pixel conversions.                                */
    hDC=GetDC(NULL);
    GetTextMetrics(hDC, &tm);
    tmy=min(tm.tmHeight, ySC/20);
    nColors=GetDeviceCaps(hDC, NUMCOLORS);
    ReleaseDC(NULL, hDC);

    /* Go create other child windows and such.                            */
    nLayout=GetProfileInt(szAppName, "layout", 1);
    InitSciCalc (TRUE);
    SetRadix(DEC);
    nTrig=0;
    CheckRadioButton(hgWnd, DEG, GRAD, nTrig+DEG);

    srand((WORD)GetTickCount());
    nInitShowWindow = 0;
    ShowWindow(hgWnd, nCmdShow);
    UpdateWindow(hgWnd);

    /* This control is created off the visible area so it's hidden.       */
    hEdit=CreateWindow("EDIT", NULL,
                       WS_CHILD | ES_LEFT,
                       -270, -15, 270, 10,
                       hgWnd, ID_ED,
		       hInst, NULL);

    /* Set no limit here.                                                 */
    SendMessage(hEdit, EM_LIMITTEXT, 0, 0L);
    hAccel=LoadAccelerators(hInst, "SA");

	 /* set up the signal proc */
	 lpSignalHandler = MakeProcInstance ((FARPROC) SignalHandler,hInst) ;
	 signal (SIGFPE,(void (*)()) lpSignalHandler) ;

    while (GetMessage(&msg, NULL, 0, 0))
        {
	if (!hStatBox || !IsDialogMessage(hStatBox, &msg))
            {
	    if (!TranslateAccelerator (hgWnd, hAccel, &msg))
                {
		TranslateMessage(&msg);
		DispatchMessage(&msg);
		}
	    }
        }

    DeleteObject(hBrushBk);
    LocalFree(hMem);
    return msg.wParam;
    }
```

## Description

Main Window Procedure. ***/ ***/ Important functions: ***/ 1) Gets text dimensions and sets conversion units correctly. ***/ ***/ 2) Checks the display device driver for color capability. ***/ If only 2 colors are available (mono, cga), bColor is ***/ set to FALSE, and the background brush is gray. If ***/ color is available, the background brush colors are read ***/ from WIN.INI and the brush is created. ***/ ***/ 3) Window and hidden edit control are created. ***/ ***/ 4) Contains message loop and deletes the brushes used. ***/ ***/

### Parameters

| Parameter | Notes |
| --- | --- |
| `hInstance` | Declared as `hInstance`. See the source comment above. |
| `hPrevInstance` | Declared as `hPrevInstance`. See the source comment above. |
| `lpszCmdLine` | Declared as `lpszCmdLine`. See the source comment above. |
| `nCmdShow` | Declared as `nCmdShow`. See the source comment above. |

### Returns

Returns a value of the declared type `int`.

### Side effects

Not stated in the source comments; see the calls and globals referenced in the body (above).

### Memory ownership

Not stated in the source comments.

### Thread safety

Not stated in the source comments.

### Interrupt safety

Not stated in the source comments.

### Complexity

Not stated in the source comments.

- Behaviour summary is taken from the comment block preceding the definition in the source.
- Global(s) declared for this file referenced by name in the body: `hgWnd`, `hAccel`, `hBrushBk`, `tm`, `rect`, `rgpsz`, `keys`, `lpszCmdLine`, `nCmdShow`.
- Calls detected in the body (see Calls section): `calcwndproc`, `initscicalc`, `setradix`, `signalhandler`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L412) | 412 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 412

/* From calmain.c */
int  PASCAL     WinMain (HANDLE, HANDLE, LPSTR, int);
BOOL FAR PASCAL FKeyFiltered (MSG *);
VOID FAR PASCAL CalTimer (BOOL);
```

## Calls

- [CalcWndProc](/functions/calc/calcwndproc) — `long FAR PASCAL CalcWndProc (hWnd, iMessage, wParam, lParam) HWND hWnd; unsigned iMessage; WORD wParam; LONG lParam;`
- [InitSciCalc](/functions/calc/initscicalc) — `void FAR PASCAL InitSciCalc (BOOL bViewChange)`
- [SetRadix](/functions/calc/setradix) — `void NEAR SetRadix (WORD wRadix)`
- [SignalHandler](/functions/calc/signalhandler) — `void FAR cdecl SignalHandler ( iType, iCode) int iType, iCode ;`

## Related

- [InitSciCalc](/functions/calc/initscicalc) (`WIN31/APPS/CALC/SCIMAIN.C:347`)
