---
title: "FnProcAbortPrint function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALPRINT.C, lines 977–994. Defined in WIN31/APPS/CALENDAR/CALPRINT.C lines 977 to 994 in the calendar module of"
keywords: ["FnProcAbortPrint", "FnProcAbortPrint", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fnprocabortprint"
sidebar_label: "FnProcAbortPrint"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FnProcAbortPrint function reference \u00b7 WIN31-docs", "name": "FnProcAbortPrint", "description": "Function defined in WIN31/APPS/CALENDAR/CALPRINT.C, lines 977\u2013994. Defined in WIN31/APPS/CALENDAR/CALPRINT.C lines 977 to 994 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fnprocabortprint", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FnProcAbortPrint", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fnprocabortprint"}]}, {"@type": "SoftwareSourceCode", "name": "FnProcAbortPrint", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L977-L994"}]}`}</script>
</Head>

# `FnProcAbortPrint`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALPRINT.C, lines 977–994.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L977-L994) |
| Line range | 977–994 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `af12bfcddb56a3a7…` |
| Symbol ID | `FnProcAbortPrint-c936eff7` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L396), lines 396–396

## Signature

```c
int FAR PASCAL FnProcAbortPrint (hDC, iReserved) HDC hDC; int iReserved;
```

## Full definition

```c
int  FAR PASCAL FnProcAbortPrint (hDC, iReserved)

HDC  hDC;
int  iReserved;

     {

     MSG msg;

     while (!vfAbortPrint && PeekMessage ((LPMSG)&msg, NULL, NULL, NULL, TRUE))
	  if (!vhwndAbortPrint || !IsDialogMessage (vhwndAbortPrint, (LPMSG)&msg))
	       {
	       TranslateMessage ((LPMSG)&msg);
	       DispatchMessage ((LPMSG)&msg);
	       }
     return (!vfAbortPrint);

     }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `hDC` | Declared in the signature as `hDC`. No further role is stated in the source comments. |
| `iReserved` | Declared in the signature as `iReserved`. No further role is stated in the source comments. |

### Returns

Returns a value of the declared type `int FAR PASCAL`.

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
- Global(s) declared for this file referenced by name in the body: `vfAbortPrint`, `vhwndAbortPrint`, `FAR`, `FAR`, `FAR`, `FAR`, `PASCAL`, `FAR`, `hDC`, `iReserved`, `msg`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L396) | 396 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 396
int  PASCAL     BeginPrint (VOID);
VOID PASCAL     EndPrint (VOID);
int  FAR PASCAL FnProcAbortPrint (HDC, int);
int  FAR PASCAL FnDlgAbortPrint (HWND, unsigned, WORD, LONG);
VOID PASCAL     CalPrintAlert(int);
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
- [FnDlgAbortPrint](/functions/calendar/fndlgabortprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:1001`)
- [DestroyAbortWnd](/functions/calendar/destroyabortwnd) (`WIN31/APPS/CALENDAR/CALPRINT.C:1037`)
- [CalPrintAlert](/functions/calendar/calprintalert) (`WIN31/APPS/CALENDAR/CALPRINT.C:1045`)
- [GetPrinterDC](/functions/calendar/getprinterdc) (`WIN31/APPS/CALENDAR/CALPRINT.C:1077`)
- [IsDefaultPrinterStillValid](/functions/calendar/isdefaultprinterstillvalid) (`WIN31/APPS/CALENDAR/CALPRINT.C:1142`)
