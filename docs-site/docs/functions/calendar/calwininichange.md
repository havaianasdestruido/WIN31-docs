---
title: "CalWinIniChange function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CAL.C, lines 771–860. Defined in WIN31/APPS/CALENDAR/CAL.C lines 771 to 860 in the calendar module of WIN31-docs."
keywords: ["CalWinIniChange", "CalWinIniChange", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/calwininichange"
sidebar_label: "CalWinIniChange"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "CalWinIniChange function reference \u00b7 WIN31-docs", "name": "CalWinIniChange", "description": "Function defined in WIN31/APPS/CALENDAR/CAL.C, lines 771\u2013860. Defined in WIN31/APPS/CALENDAR/CAL.C lines 771 to 860 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/calwininichange", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "CalWinIniChange", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/calwininichange"}]}, {"@type": "SoftwareSourceCode", "name": "CalWinIniChange", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L771-L860"}]}`}</script>
</Head>

# `CalWinIniChange`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CAL.C, lines 771–860.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L771-L860) |
| Line range | 771–860 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `9b37bed0a98a1f34…` |
| Symbol ID | `CalWinIniChange-9c6a3810` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L168), lines 168–168

## Signature

```c
VOID PASCAL CalWinIniChange()
```

## Full definition

```c
VOID PASCAL CalWinIniChange()
    {
    HMENU hMenu;
    short id, nx;
    char  ch, msgbuf[128];
    static bszDecRead=FALSE;
    LPDEVNAMES lpDevNames;

    /* Set decimal to scan for */
    if (bszDecRead)
        ch=szDec[0]; /* If we already changed it. */
    else
        ch='.';  /* First time. */

    bszDecRead=TRUE;

    /* Get the intl decimal character for use in Page Setup Box. */
    GetProfileString("intl", "sDecimal", ".", szDec, 4);

    /* Scan for . and replace with intl decimal */
    for (id=2; id<6; id++)
        {

        for (nx=0; nx < lstrlen((LPSTR)chPageText[id]); nx++)
            if (chPageText[id][nx]==ch)
                chPageText[id][nx]=szDec[0];
        }

    hMenu = GetMenu(vhwnd0);
    /* Check if a default printer exists */
    /* Fix for Bug #5607 --SANKAR-- 10-30-89 */
    if(bPrinterSetupDone)
      {
      	if(vPD.hDevNames){ /*Copy default printer device port driver to szPrinter.*/
		lpDevNames = (LPDEVNAMES)GlobalLock(vPD.hDevNames);

		if (lpDevNames)
	        {
	             /* Put in win.ini default printer style */
	             lstrcpy((LPSTR) szPrinter,
 	                          ((LPSTR)(lpDevNames) + lpDevNames->wDeviceOffset));
	             lstrcat((LPSTR) szPrinter, (LPSTR) szComma);
	             lstrcat((LPSTR) szPrinter,
 	                          ((LPSTR)(lpDevNames) + lpDevNames->wDriverOffset));
	             lstrcat((LPSTR) szPrinter, (LPSTR) szComma);
	             lstrcat((LPSTR) szPrinter,
 	                          ((LPSTR)(lpDevNames) + lpDevNames->wOutputOffset));
	             GlobalUnlock(vPD.hDevNames);
	        }
	        else
	             szPrinter[0] = 0;
	}else
		szPrinter[0] = 0;

        if(!IsDefaultPrinterStillValid((LPSTR)szPrinter))
	    bPrinterSetupDone = FALSE; /* No longer valid */
      }
    if (bPrinterSetupDone ||
        GetProfileString("windows", "device", "", msgbuf, 128))
    	EnableMenuItem(hMenu, IDCM_PRINT, MF_ENABLED);
    else
    	EnableMenuItem(hMenu, IDCM_PRINT, MF_GRAYED);
    InitTimeDate(vhInstance, vfHour24 ? GTS_24HOUR : GTS_12HOUR);

#ifdef DBCS
    {
    /* Since s1159 or s2359 could change, update cchTimeMaxDBCS
       each time win.ini is changed.  [yutakan:07/03/91]
    */
    extern int cchTimeMaxDBCS;
    int iSuffixWid;
    char sz[16];
    HDC hDispDC;

    if(hDispDC = GetDC(NULL))
      {
	GetTimeSz ( SAMPLETIME, sz);
	iSuffixWid = LOWORD(GetTextExtent(hDispDC,&sz[6],lstrlen((LPSTR)&sz[6])));
	cchTimeMaxDBCS =iSuffixWid / LOWORD(GetTextExtent(hDispDC,vszBlank,1));
	ReleaseDC (NULL, hDispDC);

	/* For Appointment Description Window */
	vxcoQdFirst = vxcoAmPm + iSuffixWid + vcxFontMax;
      }
    }
#endif

    /* Force repainting of windows that contain date time strings. */
    InvalidateRect(vhwnd0,  NULL, TRUE);
    }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

This function declares no parameters.

### Returns

Returns a value of the declared type `VOID PASCAL`.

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
- Global(s) declared for this file referenced by name in the body: `szComma`, `PASCAL`.
- Calls detected in the body (see Calls section): `lstrlen`, `lstrcpy`, `lstrcat`, `isdefaultprinterstillvalid`, `gettimesz`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L609) | 609 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L610) | 610 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L168) | 168 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 609

	 case WM_WININICHANGE:
	     CalWinIniChange();
	     break;

```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 610

     /* Initialize according to values from win.ini */
     CalWinIniChange();

	if (ProcessShellOptions(lpszCmdLine,vhwnd0))
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 168
VOID PASCAL     far CalSetFocus (HWND);
VOID PASCAL     InitMenuItems (VOID);
VOID PASCAL     CalWinIniChange(VOID);


```

## Calls

- [GetTimeSz](/functions/calendar/gettimesz) — `int PASCAL GetTimeSz (tm, sz) TM tm; /* The time to convert. */ char *sz; /* pointer to the buffer to receive the string - the caller should allocate CCHTIMESZ chars. */`
- [IsDefaultPrinterStillValid](/functions/calendar/isdefaultprinterstillvalid) — `BOOL FAR PASCAL IsDefaultPrinterStillValid(lpszPrinter) LPSTR lpszPrinter;`
- [lstrcat](/functions/calc/lstrcat) — `PASCAL lstrcat (LPSTR, LPSTR)`
- [lstrcpy](/functions/calc/lstrcpy) — `PASCAL lstrcpy (LPSTR, LPSTR)`
- [lstrlen](/functions/calc/lstrlen) — `PASCAL lstrlen (LPSTR)`

## Related

- [FCalSize](/functions/calendar/fcalsize) (`WIN31/APPS/CALENDAR/CAL.C:24`)
- [FileDragOpen](/functions/calendar/filedragopen) (`WIN31/APPS/CALENDAR/CAL.C:147`)
- [doDrop](/functions/calendar/dodrop) (`WIN31/APPS/CALENDAR/CAL.C:163`)
- [CalWndProc](/functions/calendar/calwndproc) (`WIN31/APPS/CALENDAR/CAL.C:183`)
- [XcoWnd1](/functions/calendar/xcownd1) (`WIN31/APPS/CALENDAR/CAL.C:628`)
- [YcoWnd1](/functions/calendar/ycownd1) (`WIN31/APPS/CALENDAR/CAL.C:652`)
- [CalSetFocus](/functions/calendar/calsetfocus) (`WIN31/APPS/CALENDAR/CAL.C:677`)
- [InitMenuItems](/functions/calendar/initmenuitems) (`WIN31/APPS/CALENDAR/CAL.C:687`)
