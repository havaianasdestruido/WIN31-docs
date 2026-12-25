---
title: "GetDateDisp function reference · WIN31-docs"
description: "GetDateDisp - convert the date to an ASCII string of the form: weekday, month, day, year. Defined in WIN31/APPS/CALENDAR/CAL2.C lines 266 to 278 in the"
keywords: ["GetDateDisp", "GetDateDisp", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/getdatedisp"
sidebar_label: "GetDateDisp"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "GetDateDisp function reference \u00b7 WIN31-docs", "name": "GetDateDisp", "description": "GetDateDisp - convert the date to an ASCII string of the form: weekday, month, day, year. Defined in WIN31/APPS/CALENDAR/CAL2.C lines 266 to 278 in the", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/getdatedisp", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "GetDateDisp", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/getdatedisp"}]}, {"@type": "SoftwareSourceCode", "name": "GetDateDisp", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L266-L278"}]}`}</script>
</Head>

# `GetDateDisp`

GetDateDisp - convert the date to an ASCII string of the form: weekday, month, day, year.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L266-L278) |
| Line range | 266–278 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `1178b6a7d2c09e8c…` |
| Symbol ID | `GetDateDisp-2944b223` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L180), lines 180–180

## Signature

```c
VOID PASCAL GetDateDisp (pd3, sz) D3 *pd3; char *sz;
```

## Full definition

```c
VOID PASCAL GetDateDisp (pd3, sz)
    D3   *pd3;
    char *sz;
    {
    DOSDATE dd;

    dd.dayofweek = 0xff;        /* so it'll calculate day of week */
    dd.year = pd3->wYear + 1980;
    dd.month = pd3->wMonth + 1;
    dd.day = pd3->wDay + 1;

    GetLongDateString(&dd, sz, GDS_LONG | GDS_DAYOFWEEK);
    }
```

## Description

GetDateDisp - convert the date to an ASCII string of the form: weekday, month, day, year. For example, "Sunday, March 30, 1985". ***/

### Parameters

| Parameter | Notes |
| --- | --- |
| `pd3` | Declared as `pd3`. See the source comment above. |
| `sz` | Declared as `sz`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `sz`, `pd3`, `pd3`, `sz`, `sz`, `sz`, `sz`, `pd3`, `pd3`, `sz`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| DispDate | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L238) | 238 | call | confirmed |
| PrintHeading | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L576) | 576 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L180) | 180 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL2.C, line 238

     /* Convert the current date into an ASCII string. */
     GetDateDisp (pd3, sz);

     /* Erase the background */
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 576
	  FillBuf (vpchPrintBuf, viLeftMarginLen, ' '); /* pad margin space
							   with blanks */
	  GetDateDisp (&d3, vpchPrintBuf + viLeftMarginLen);

	  if (!PrintLine ())
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 180
char * PASCAL   CopySz (char *, char *);
VOID PASCAL far DispDate (HDC, D3 *);
VOID PASCAL     GetDateDisp (D3 *, char *);
BYTE * PASCAL   FillBuf (BYTE *, int, BYTE);
char * PASCAL   WordToASCII (WORD, char *, BOOL);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [CalPaint](/functions/calendar/calpaint) (`WIN31/APPS/CALENDAR/CAL2.C:31`)
- [DrawArrow](/functions/calendar/drawarrow) (`WIN31/APPS/CALENDAR/CAL2.C:105`)
- [DrawArrowBorder](/functions/calendar/drawarrowborder) (`WIN31/APPS/CALENDAR/CAL2.C:119`)
- [DispTime](/functions/calendar/disptime) (`WIN31/APPS/CALENDAR/CAL2.C:132`)
- [GetTimeSz](/functions/calendar/gettimesz) (`WIN31/APPS/CALENDAR/CAL2.C:153`)
- [ByteTo2Digs](/functions/calendar/byteto2digs) (`WIN31/APPS/CALENDAR/CAL2.C:202`)
- [CopySz](/functions/calendar/copysz) (`WIN31/APPS/CALENDAR/CAL2.C:217`)
- [DispDate](/functions/calendar/dispdate) (`WIN31/APPS/CALENDAR/CAL2.C:228`)
- [FillBuf](/functions/calendar/fillbuf) (`WIN31/APPS/CALENDAR/CAL2.C:285`)
- [WordToASCII](/functions/calendar/wordtoascii) (`WIN31/APPS/CALENDAR/CAL2.C:302`)
- [GetDashDateSel](/functions/calendar/getdashdatesel) (`WIN31/APPS/CALENDAR/CAL2.C:340`)
- [FGetTmFromTimeSz](/functions/calendar/fgettmfromtimesz) (`WIN31/APPS/CALENDAR/CAL2.C:374`)
- [SkipSpace](/functions/calendar/skipspace) (`WIN31/APPS/CALENDAR/CAL2.C:396`)
- [FGetWord](/functions/calendar/fgetword) (`WIN31/APPS/CALENDAR/CAL2.C:409`)
- [ChUpperCase](/functions/calendar/chuppercase) (`WIN31/APPS/CALENDAR/CAL2.C:441`)
- [FD3FromDateSz](/functions/calendar/fd3fromdatesz) (`WIN31/APPS/CALENDAR/CAL2.C:457`)
- [GetD3FromDt](/functions/calendar/getd3fromdt) (`WIN31/APPS/CALENDAR/CAL2.C:480`)
- [SetEcText](/functions/calendar/setectext) (`WIN31/APPS/CALENDAR/CAL2.C:522`)
