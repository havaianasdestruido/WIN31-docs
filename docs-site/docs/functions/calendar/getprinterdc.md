---
title: "GetPrinterDC function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALPRINT.C, lines 1077–1119. Defined in WIN31/APPS/CALENDAR/CALPRINT.C lines 1077 to 1119 in the calendar module of"
keywords: ["GetPrinterDC", "GetPrinterDC", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/getprinterdc"
sidebar_label: "GetPrinterDC"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "GetPrinterDC function reference \u00b7 WIN31-docs", "name": "GetPrinterDC", "description": "Function defined in WIN31/APPS/CALENDAR/CALPRINT.C, lines 1077\u20131119. Defined in WIN31/APPS/CALENDAR/CALPRINT.C lines 1077 to 1119 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/getprinterdc", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "GetPrinterDC", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/getprinterdc"}]}, {"@type": "SoftwareSourceCode", "name": "GetPrinterDC", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L1077-L1119"}]}`}</script>
</Head>

# `GetPrinterDC`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALPRINT.C, lines 1077–1119.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L1077-L1119) |
| Line range | 1077–1119 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `01064c700c998007…` |
| Symbol ID | `GetPrinterDC-dd9eb6d2` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L441), lines 441–441

## Signature

```c
int PASCAL far GetPrinterDC()
```

## Full definition

```c
int PASCAL far GetPrinterDC()
    {
    extern BOOL bPrinterSetupDone;  
    LPDEVMODE lpDevMode;
    LPDEVNAMES lpDevNames;

    if(!bPrinterSetupDone){ /* Retrieve default printer if none selected. */
    	vPD.Flags = PD_RETURNDEFAULT|PD_PRINTSETUP;
	vPD.hDevNames = NULL;
	vPD.hDevMode  = NULL;
	PrintDlg(&vPD);
    }

    if(!vPD.hDevNames)
    	return -2;

    lpDevNames  = (LPDEVNAMES)GlobalLock(vPD.hDevNames);
    
    if(vPD.hDevMode)
    	lpDevMode = (LPDEVMODE)GlobalLock(vPD.hDevMode);
    else
    	lpDevMode = NULL;


    /*  For pre 3.0 Drivers,hDevMode will be null  from Commdlg so lpDevMode 
     *	will be NULL after GlobalLock()
     */

    vPD.hDC = CreateDC((LPSTR)lpDevNames+lpDevNames->wDriverOffset,
                           (LPSTR)lpDevNames+lpDevNames->wDeviceOffset,
			   (LPSTR)lpDevNames+lpDevNames->wOutputOffset,
			   lpDevMode);
    
    GlobalUnlock(vPD.hDevNames);

    if (vPD.hDevMode)
    	GlobalUnlock(vPD.hDevMode);

    if(!vPD.hDC)
    	return -2;
    else	
	return vPD.hDC;
    }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

This function declares no parameters.

### Returns

Returns a value of the declared type `int PASCAL far`.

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `hDC`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CheckMarginNums | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L183) | 183 | call | confirmed |
| BeginPrint | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L914) | 914 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L441) | 441 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 183
        }

    if (((int)(hPrintDC = GetPrinterDC())) < 0)
        return FALSE;

```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 914

     /* If can't create print DC, return FALSE to indicate can't print. */
     if (((int)(vhDCPrint = GetPrinterDC())) < 0)
	  return (SP_ERROR);

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 441
BOOL PASCAL   far cDlgCheckFileName(char *);
void PASCAL   far DlgCheckOkEnable(HWND, int, unsigned);
int  PASCAL   far GetPrinterDC(VOID);
VOID PASCAL   far DlgInitSaveAs(HWND, int, int, int, POFSTRUCT);
char * PASCAL far PFileInPath(char *);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [FnPrint](/functions/calendar/fnprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:98`)
- [Print](/functions/calendar/print) (`WIN31/APPS/CALENDAR/CALPRINT.C:144`)
- [atopix](/functions/calendar/atopix) (`WIN31/APPS/CALENDAR/CALPRINT.C:336`)
- [PrintDate](/functions/calendar/printdate) (`WIN31/APPS/CALENDAR/CALPRINT.C:370`)
- [PrintHeading](/functions/calendar/printheading) (`WIN31/APPS/CALENDAR/CALPRINT.C:557`)
- [PrintBlankLn](/functions/calendar/printblankln) (`WIN31/APPS/CALENDAR/CALPRINT.C:592`)
- [PrintLine](/functions/calendar/printline) (`WIN31/APPS/CALENDAR/CALPRINT.C:608`)
- [PrintHeaderFooter](/functions/calendar/printheaderfooter) (`WIN31/APPS/CALENDAR/CALPRINT.C:650`)
- [TranslateString](/functions/calendar/translatestring) (`WIN31/APPS/CALENDAR/CALPRINT.C:707`)
- [NewPage](/functions/calendar/newpage) (`WIN31/APPS/CALENDAR/CALPRINT.C:882`)
- [BeginPrint](/functions/calendar/beginprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:902`)
- [EndPrint](/functions/calendar/endprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:950`)
- [FnProcAbortPrint](/functions/calendar/fnprocabortprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:977`)
- [FnDlgAbortPrint](/functions/calendar/fndlgabortprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:1001`)
- [DestroyAbortWnd](/functions/calendar/destroyabortwnd) (`WIN31/APPS/CALENDAR/CALPRINT.C:1037`)
- [CalPrintAlert](/functions/calendar/calprintalert) (`WIN31/APPS/CALENDAR/CALPRINT.C:1045`)
- [IsDefaultPrinterStillValid](/functions/calendar/isdefaultprinterstillvalid) (`WIN31/APPS/CALENDAR/CALPRINT.C:1142`)
