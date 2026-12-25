---
title: "SkipSpace function reference · WIN31-docs"
description: "SkipSpace - skip spaces in a sz. Defined in WIN31/APPS/CALENDAR/CAL2.C lines 396 to 401 in the calendar module of WIN31-docs."
keywords: ["SkipSpace", "SkipSpace", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/skipspace"
sidebar_label: "SkipSpace"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "SkipSpace function reference \u00b7 WIN31-docs", "name": "SkipSpace", "description": "SkipSpace - skip spaces in a sz. Defined in WIN31/APPS/CALENDAR/CAL2.C lines 396 to 401 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/skipspace", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "SkipSpace", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/skipspace"}]}, {"@type": "SoftwareSourceCode", "name": "SkipSpace", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L396-L401"}]}`}</script>
</Head>

# `SkipSpace`

SkipSpace - skip spaces in a sz.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L396-L401) |
| Line range | 396–401 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `ad7eeeda323dd6eb…` |
| Symbol ID | `SkipSpace-2af3afc8` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L185), lines 185–185

## Signature

```c
VOID PASCAL SkipSpace (psz) char **psz;
```

## Full definition

```c
VOID PASCAL SkipSpace (psz)
     char **psz;
     {
     while (**psz == ' ')
          (*psz)++;
     }
```

## Description

SkipSpace - skip spaces in a sz. ****/

### Parameters

| Parameter | Notes |
| --- | --- |
| `psz` | Declared as `psz`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `psz`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| GetDrive | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L513) | 513 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L185) | 185 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 513
     /* Skip leading spaces. */
     pch = szFileSpec;
     SkipSpace (&pch);

     /* If the second character is a colon, the first character is a drive
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 185
VOID PASCAL     GetDashDateSel (char *);
BOOL PASCAL     FGetTmFromTimeSz (char *, TM *);
VOID PASCAL     SkipSpace (char **);
BOOL PASCAL     FGetWord (char **, WORD *);
char PASCAL     ChUpperCase (char);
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
- [GetDateDisp](/functions/calendar/getdatedisp) (`WIN31/APPS/CALENDAR/CAL2.C:266`)
- [FillBuf](/functions/calendar/fillbuf) (`WIN31/APPS/CALENDAR/CAL2.C:285`)
- [WordToASCII](/functions/calendar/wordtoascii) (`WIN31/APPS/CALENDAR/CAL2.C:302`)
- [GetDashDateSel](/functions/calendar/getdashdatesel) (`WIN31/APPS/CALENDAR/CAL2.C:340`)
- [FGetTmFromTimeSz](/functions/calendar/fgettmfromtimesz) (`WIN31/APPS/CALENDAR/CAL2.C:374`)
- [FGetWord](/functions/calendar/fgetword) (`WIN31/APPS/CALENDAR/CAL2.C:409`)
- [ChUpperCase](/functions/calendar/chuppercase) (`WIN31/APPS/CALENDAR/CAL2.C:441`)
- [FD3FromDateSz](/functions/calendar/fd3fromdatesz) (`WIN31/APPS/CALENDAR/CAL2.C:457`)
- [GetD3FromDt](/functions/calendar/getd3fromdt) (`WIN31/APPS/CALENDAR/CAL2.C:480`)
- [SetEcText](/functions/calendar/setectext) (`WIN31/APPS/CALENDAR/CAL2.C:522`)
