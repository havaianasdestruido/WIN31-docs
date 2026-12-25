---
title: "CalPrintAlert function reference · WIN31-docs"
description: "Post printing error message box */ Defined in WIN31/APPS/CALENDAR/CALPRINT.C lines 1045 to 1062 in the calendar module of WIN31-docs."
keywords: ["CalPrintAlert", "CalPrintAlert", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/calprintalert"
sidebar_label: "CalPrintAlert"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "CalPrintAlert function reference \u00b7 WIN31-docs", "name": "CalPrintAlert", "description": "Post printing error message box */ Defined in WIN31/APPS/CALENDAR/CALPRINT.C lines 1045 to 1062 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/calprintalert", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "CalPrintAlert", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/calprintalert"}]}, {"@type": "SoftwareSourceCode", "name": "CalPrintAlert", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L1045-L1062"}]}`}</script>
</Head>

# `CalPrintAlert`

Post printing error message box */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L1045-L1062) |
| Line range | 1045–1062 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `7dbde56bd11394a5…` |
| Symbol ID | `CalPrintAlert-1c630558` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L398), lines 398–398

## Signature

```c
VOID PASCAL CalPrintAlert(iErr) int iErr;
```

## Full definition

```c
VOID PASCAL CalPrintAlert(iErr)
int iErr;
    {
    int     iszErr;

    if (iErr == SP_USERABORT)  /* If they intended to do it, don't yell */
        return;                /* 5 March 1991    clarkc                */

    /* Map error code to string index */
    if (iErr == SP_OUTOFDISK)
	iszErr = IDS_NEDSTP;
    else if (iErr == SP_OUTOFMEMORY)
	iszErr = IDS_NEMTP;
    else iszErr = IDS_CANNOTPRINT;

    AlertBox (vrgsz[iszErr], PFileInPath (vszFileSpec),
	      MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
    }
```

## Description

Post printing error message box */

### Parameters

| Parameter | Notes |
| --- | --- |
| `iErr` | Declared as `iErr`. See the source comment above. |

### Returns

Returns a value of the declared type `VOID`.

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
- Global(s) declared for this file referenced by name in the body: `PFileInPath`, `PASCAL`, `iErr`.
- Calls detected in the body (see Calls section): `alertbox`, `pfileinpath`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| Print | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L170) | 170 | call | confirmed |
| Print | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L225) | 225 | call | confirmed |
| NewPage | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L889) | 889 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L398) | 398 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 170
	  {
	  /* Unable to get print DC - display error and give up. */
	  CalPrintAlert(iErr);
	  return;
	  }
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 225
         {
         /* Tell user that there's not memory to do this... */
         CalPrintAlert(SP_OUTOFMEMORY);
         return;
         }
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 889
     if ((iErr = Escape(vhDCPrint, NEWFRAME, 0, (LPSTR)NULL, (LPSTR)0)) < 0) {
	 EndPrint();
	 CalPrintAlert(iErr);
	 return FALSE;
     }
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 398
int  FAR PASCAL FnProcAbortPrint (HDC, int);
int  FAR PASCAL FnDlgAbortPrint (HWND, unsigned, WORD, LONG);
VOID PASCAL     CalPrintAlert(int);
int             atopix(char *, int);

```

## Calls

- [AlertBox](/functions/calendar/alertbox) — `int PASCAL AlertBox (szText1, szText2, wStyle) char *szText1; char *szText2; WORD wStyle;`
- [PFileInPath](/functions/calendar/pfileinpath) — `char * PASCAL PFileInPath(sz) register char *sz;`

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
- [GetPrinterDC](/functions/calendar/getprinterdc) (`WIN31/APPS/CALENDAR/CALPRINT.C:1077`)
- [IsDefaultPrinterStillValid](/functions/calendar/isdefaultprinterstillvalid) (`WIN31/APPS/CALENDAR/CALPRINT.C:1142`)
