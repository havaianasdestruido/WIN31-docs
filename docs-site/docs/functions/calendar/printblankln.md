---
title: "PrintBlankLn function reference · WIN31-docs"
description: "PrintBlankLn */ Defined in WIN31/APPS/CALENDAR/CALPRINT.C lines 592 to 601 in the calendar module of WIN31-docs. Signature int PASCAL PrintBlankLn (cln) int"
keywords: ["PrintBlankLn", "PrintBlankLn", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/printblankln"
sidebar_label: "PrintBlankLn"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "PrintBlankLn function reference \u00b7 WIN31-docs", "name": "PrintBlankLn", "description": "PrintBlankLn */ Defined in WIN31/APPS/CALENDAR/CALPRINT.C lines 592 to 601 in the calendar module of WIN31-docs. Signature int PASCAL PrintBlankLn (cln) int", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/printblankln", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "PrintBlankLn", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/printblankln"}]}, {"@type": "SoftwareSourceCode", "name": "PrintBlankLn", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L592-L601"}]}`}</script>
</Head>

# `PrintBlankLn`

PrintBlankLn */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L592-L601) |
| Line range | 592–601 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `20747441adb1547c…` |
| Symbol ID | `PrintBlankLn-01233249` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L390), lines 390–390

## Signature

```c
int PASCAL PrintBlankLn (cln) int cln;
```

## Full definition

```c
int  PASCAL PrintBlankLn (cln)
     int  cln;
     {
     *vpchPrintBuf = '\0';
     while (cln--)
         if (!PrintLine ())
             return FALSE;

     return TRUE;
     }
```

## Description

PrintBlankLn */

### Parameters

| Parameter | Notes |
| --- | --- |
| `cln` | Declared as `cln`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `vpchPrintBuf`, `PASCAL`, `cln`.
- Calls detected in the body (see Calls section): `printline`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| PrintDate | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L465) | 465 | call | confirmed |
| PrintHeading | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L580) | 580 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L390) | 390 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 465
          if (vclnDate != 0)
              {
              if (!PrintBlankLn (CLNAFTERAPPOINTMENTS))
                   goto error0;
              }
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 580
	  if (!PrintLine ())
		return FALSE;
	  if (!PrintBlankLn (CLNAFTERHEADING))
		return FALSE;
	  }
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 390
BOOL PASCAL     PrintDate (int, DT, BOOL);
BOOL PASCAL     PrintHeading (DT);
BOOL PASCAL     PrintBlankLn (int);
BOOL PASCAL     PrintLine (VOID);
BOOL PASCAL     NewPage (VOID);
```

## Calls

- [PrintLine](/functions/calendar/printline) — `BOOL PASCAL PrintLine ()`

## Related

- [FnPrint](/functions/calendar/fnprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:98`)
- [Print](/functions/calendar/print) (`WIN31/APPS/CALENDAR/CALPRINT.C:144`)
- [atopix](/functions/calendar/atopix) (`WIN31/APPS/CALENDAR/CALPRINT.C:336`)
- [PrintDate](/functions/calendar/printdate) (`WIN31/APPS/CALENDAR/CALPRINT.C:370`)
- [PrintHeading](/functions/calendar/printheading) (`WIN31/APPS/CALENDAR/CALPRINT.C:557`)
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
- [GetPrinterDC](/functions/calendar/getprinterdc) (`WIN31/APPS/CALENDAR/CALPRINT.C:1077`)
- [IsDefaultPrinterStillValid](/functions/calendar/isdefaultprinterstillvalid) (`WIN31/APPS/CALENDAR/CALPRINT.C:1142`)
