---
title: "GetDashDateSel function reference · WIN31-docs"
description: "GetDashDateSel - convert the selected date to an ASCII string of the form: mm-dd-yyyy. Defined in WIN31/APPS/CALENDAR/CAL2.C lines 340 to 357 in the calendar"
keywords: ["GetDashDateSel", "GetDashDateSel", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/getdashdatesel"
sidebar_label: "GetDashDateSel"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "GetDashDateSel function reference \u00b7 WIN31-docs", "name": "GetDashDateSel", "description": "GetDashDateSel - convert the selected date to an ASCII string of the form: mm-dd-yyyy. Defined in WIN31/APPS/CALENDAR/CAL2.C lines 340 to 357 in the calendar", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/getdashdatesel", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "GetDashDateSel", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/getdashdatesel"}]}, {"@type": "SoftwareSourceCode", "name": "GetDashDateSel", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L340-L357"}]}`}</script>
</Head>

# `GetDashDateSel`

GetDashDateSel - convert the selected date to an ASCII string of the form: mm-dd-yyyy.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L340-L357) |
| Line range | 340–357 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `b21afab1a65eb9cb…` |
| Symbol ID | `GetDashDateSel-119118d6` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L183), lines 183–183

## Signature

```c
VOID PASCAL GetDashDateSel (sz) char *sz;
```

## Full definition

```c
VOID PASCAL GetDashDateSel (sz)
     char *sz;
     {
#ifndef NOCOMMON
    DOSDATE dd;

    dd.month = vd3Sel.wMonth + 1;
    dd.day = vd3Sel.wDay + 1;
    dd.year = vd3Sel.wYear + 1980;
    GetDateString(&dd, sz, GDS_SHORT);
#else
     sz = WordToASCII ((WORD)(vd3Sel.wMonth + 1), sz, FALSE);
     *sz++ = '-';
     sz = WordToASCII ((WORD)(vd3Sel.wDay + 1), sz, FALSE);
     *sz++ = '-';
     *(WordToASCII ((WORD)(vd3Sel.wYear + 1980), sz, FALSE)) = '\0';
#endif
     }
```

## Description

GetDashDateSel - convert the selected date to an ASCII string of the form: mm-dd-yyyy. For example, "4-21-1985". ***/

### Parameters

| Parameter | Notes |
| --- | --- |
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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `WordToASCII`, `sz`, `sz`, `sz`, `sz`, `sz`, `sz`.
- Calls detected in the body (see Calls section): `wordtoascii`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FnPrint | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L113) | 113 | call | confirmed |
| FnRemove | [WIN31/APPS/CALENDAR/CALREM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L45) | 45 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L183) | 183 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 113
	       vhwndDialog = hwnd;

               GetDashDateSel (szFromDate);
	       SetDlgItemText (hwnd, IDCN_FROMDATE, (LPSTR)szFromDate);
	       return (TRUE);
```

```c
// File: WIN31/APPS/CALENDAR/CALREM.C, line 45

               /* Get date string for currently selected day */
               GetDashDateSel (sz);
               SetDlgItemText (hwnd, IDCN_FROMDATE, (LPSTR)sz);
               return (TRUE);
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 183
BYTE * PASCAL   FillBuf (BYTE *, int, BYTE);
char * PASCAL   WordToASCII (WORD, char *, BOOL);
VOID PASCAL     GetDashDateSel (char *);
BOOL PASCAL     FGetTmFromTimeSz (char *, TM *);
VOID PASCAL     SkipSpace (char **);
```

## Calls

- [WordToASCII](/functions/calendar/wordtoascii) — `char * PASCAL WordToASCII (w, pch, fLeadZero) WORD w; /* Word to convert. */ char *pch; /* Pointer to output buffer. */ BOOL fLeadZero; /* TRUE for leading zeroes, FALSE to suppress leading zeroes. */`

## Related

- [CalPaint](/functions/calendar/calpaint) (`WIN31/APPS/CALENDAR/CAL2.C:31`)
- [DrawArrow](/functions/calendar/drawarrow) (`WIN31/APPS/CALENDAR/CAL2.C:105`)
- [DrawArrowBorder](/functions/calendar/drawarrowborder) (`WIN31/APPS/CALENDAR/CAL2.C:119`)
- [DispTime](/functions/calendar/disptime) (`WIN31/APPS/CALENDAR/CAL2.C:132`)
- [GetTimeSz](/functions/calendar/gettimesz) (`WIN31/APPS/CALENDAR/CAL2.C:153`)
- [ByteTo2Digs](/functions/calendar/byteto2digs) (`WIN31/APPS/CALENDAR/CAL2.C:202`)
- [CopySz](/functions/calendar/copysz) (`WIN31/APPS/CALENDAR/CAL2.C:217`)
- [DispDate](/functions/calendar/dispdate) (`WIN31/APPS/CALENDAR/CAL2.C:228`)
- [GetDateDisp](/functions/calendar/getdatedisp) (`WIN31/APPS/CALENDAR/CAL2.C:266`)
- [FillBuf](/functions/calendar/fillbuf) (`WIN31/APPS/CALENDAR/CAL2.C:285`)
- [WordToASCII](/functions/calendar/wordtoascii) (`WIN31/APPS/CALENDAR/CAL2.C:302`)
- [FGetTmFromTimeSz](/functions/calendar/fgettmfromtimesz) (`WIN31/APPS/CALENDAR/CAL2.C:374`)
- [SkipSpace](/functions/calendar/skipspace) (`WIN31/APPS/CALENDAR/CAL2.C:396`)
- [FGetWord](/functions/calendar/fgetword) (`WIN31/APPS/CALENDAR/CAL2.C:409`)
- [ChUpperCase](/functions/calendar/chuppercase) (`WIN31/APPS/CALENDAR/CAL2.C:441`)
- [FD3FromDateSz](/functions/calendar/fd3fromdatesz) (`WIN31/APPS/CALENDAR/CAL2.C:457`)
- [GetD3FromDt](/functions/calendar/getd3fromdt) (`WIN31/APPS/CALENDAR/CAL2.C:480`)
- [SetEcText](/functions/calendar/setectext) (`WIN31/APPS/CALENDAR/CAL2.C:522`)
