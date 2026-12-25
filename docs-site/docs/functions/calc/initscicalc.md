---
title: "InitSciCalc function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALC/SCIMAIN.C, lines 347–449. Defined in WIN31/APPS/CALC/SCIMAIN.C lines 347 to 449 in the calc module of WIN31-docs."
keywords: ["InitSciCalc", "InitSciCalc", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/initscicalc"
sidebar_label: "InitSciCalc"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "InitSciCalc function reference \u00b7 WIN31-docs", "name": "InitSciCalc", "description": "Function defined in WIN31/APPS/CALC/SCIMAIN.C, lines 347\u2013449. Defined in WIN31/APPS/CALC/SCIMAIN.C lines 347 to 449 in the calc module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/initscicalc", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "InitSciCalc", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/initscicalc"}]}, {"@type": "SoftwareSourceCode", "name": "InitSciCalc", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIMAIN.C#L347-L449"}]}`}</script>
</Head>

# `InitSciCalc`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALC/SCIMAIN.C, lines 347–449.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCIMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIMAIN.C#L347-L449) |
| Line range | 347–449 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `09944ae1ca3b6151…` |
| Symbol ID | `InitSciCalc-71bae415` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L232), lines 232–232

## Signature

```c
void FAR PASCAL InitSciCalc (BOOL bViewChange)
```

## Full definition

```c
void FAR PASCAL InitSciCalc (BOOL bViewChange)
    {
    char           szColor[20], chLastDec;
    HDC            hDC;
    short          nx;
    HMENU          hMenu;
    RECT           rect;
    DWORD          dwTemp;
    BOOL           bRepaint=FALSE, bIconic;
    static WORD    wID[15]={BIN, OCT, DEC, HEX, DEG,RAD, GRAD,
                            INV, HYP, DISPLAY,
			    MEMTEXT, PARTEXT, STATTEXT, //MICRO,
                            MEMTEXT+1+0x8000,
                            DISPLAY+1+0x8000};

    /* Check the number of colors that the display is capable of.         */
    if (nColors==2)
        {
        GetProfileString(szAppName, szBack, "8421504", szColor, 10);
        bColor=FALSE;
	}
    else
        /* Read the RGB values from WIN.INI and create the bkgr brush.    */
        GetProfileString(szAppName, szBack, "-1", szColor, 10);


    if (szColor[0]=='-')
        dwTemp=GetSysColor(COLOR_APPWORKSPACE);
    else
        dwTemp=atol(szColor);

    /* If the color hasn't changed, don't bother repainting.              */
    if (dwTemp!=dwBk)
        {
        dwBk=dwTemp;
        hBrushBk=CreateSolidBrush(dwBk);
        bRepaint=TRUE;
        }

    chLastDec=szDec[0];
    GetProfileString("intl", "sDecimal", ".", szDec, 5);


    /* If the decimal character, the color, or the view changed, bag it.  */
    if (szDec[0]==chLastDec && !bRepaint && !bViewChange)
        return;

    if (*(rgpsz[IDS_DECIMAL])==chLastDec)
	*(rgpsz[IDS_DECIMAL])=szDec[0];

    if (IsIconic(hgWnd))
        return;

	/* set focus back to the main window. This is necessary because some
	   one may click on HEX,DEC etc. buttons and then move to standard mode
		These buttons will retain focus and will obliterate a part of display
		in standard mode (bug # 7278 */

    if (nInitShowWindow != SW_SHOWMINNOACTIVE)
	 SetFocus (hgWnd) ;

    InvalidateRect(hgWnd, NULL, TRUE);

    /* Change the size of the window as needed. 			  */
    nCalc=nLayout;
    if (!nCalc)
        {
        tmw=(xLen-(2*BORDER)-(10*SEP))/11; /* Width of standard key.      */
        xBordAdd=(xLen-((tmw*11)+(10*SEP)+(2*BORDER)))/2;

        SetWindowPos(hgWnd, NULL, 0,0,xSC,ySC,SWP_NOMOVE | SWP_NOACTIVATE);
        }
    else
        {
        xsLen=xLen*13/24;
        tmw=(xsLen-(2*BORDER)-(5*SEP))/6; /* Width of standard key.        */
        xBordAdd=(xsLen-((tmw*6)+(5*SEP)+(2*BORDER)))/2;

        SetWindowPos(hgWnd, NULL, 0,0, xsLen, ySC*4/5, SWP_NOMOVE | SWP_NOACTIVATE);
        }

    hMenu=GetSubMenu(GetMenu(hgWnd), 1);
    CheckMenuItem(hMenu, nCalc,   MF_BYPOSITION | MF_CHECKED  );
    CheckMenuItem(hMenu, 1-nCalc, MF_BYPOSITION | MF_UNCHECKED);

    /* White out the whole client area so that all the ShowWindows do      */
    /* not make a noticable mark on the calc body.                         */
    SetRect(&rect, 0, 0, xSC, ySC);
    hDC=GetDC(hgWnd);
    FillRect(hDC, &rect, GetStockObject(WHITE_BRUSH));
    ReleaseDC(hgWnd, hDC);

    for(nx=0; nx<15; nx++)
        ShowWindow(GetDlgItem(hgWnd, wID[nx] & 0x7FFF),
            !(nCalc ^ (wID[nx]>>15)));

    if (nCalc)
        SetRadix(DEC);

    SetDlgItemText(hgWnd,MEMTEXT+nCalc,(fpMem) ? (" M"):(szBlank));

    return;
    }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `bViewChange` | Declared in the signature as `BOOL bViewChange`. No further role is stated in the source comments. |

### Returns

Returns a value of the declared type `void FAR PASCAL`.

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

- Summary marked **Inferred** from the file header/signature only — no descriptive comment precedes this definition.
- Global(s) declared for this file referenced by name in the body: `nCalc`, `hgWnd`, `hBrushBk`, `rect`, `dwBk`, `color`, `rgpsz`, `FAR`, `FAR`.
- Calls detected in the body (see Calls section): `setradix`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L232) | 232 | call | confirmed |
| WinMain | [WIN31/APPS/CALC/SCIMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIMAIN.C#L303) | 303 | call | confirmed |
| MenuFunctions | [WIN31/APPS/CALC/SCIMENU.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIMENU.C#L252) | 252 | call | confirmed |
| CalcWndProc | [WIN31/APPS/CALC/SCIPROC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIPROC.C#L131) | 131 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 232
void   FAR PASCAL DisplayError (short);
void   FAR PASCAL EnableToggles(BOOL bEnable);
void   FAR PASCAL InitSciCalc (BOOL);
void   FAR PASCAL MenuFunctions(WORD);
void   FAR PASCAL SciCalcFunctions (WORD);
```

```c
// File: WIN31/APPS/CALC/SCIMAIN.C, line 303
    /* Go create other child windows and such.                            */
    nLayout=GetProfileInt(szAppName, "layout", 1);
    InitSciCalc (TRUE);
    SetRadix(DEC);
    nTrig=0;
```

```c
// File: WIN31/APPS/CALC/SCIMENU.C, line 252
                bFirstPaint=TRUE;

                InitSciCalc (TRUE);
                }

```

```c
// File: WIN31/APPS/CALC/SCIPROC.C, line 131

            /* Always call if lParam==0 */
            InitSciCalc (FALSE);
            break;

```

## Calls

- [SetRadix](/functions/calc/setradix) — `void NEAR SetRadix (WORD wRadix)`

## Related

- [WinMain](/functions/calc/winmain) (`WIN31/APPS/CALC/SCIMAIN.C:228`)
