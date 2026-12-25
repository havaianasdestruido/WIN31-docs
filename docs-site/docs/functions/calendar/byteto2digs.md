---
title: "ByteTo2Digs function reference · WIN31-docs"
description: "ByteTo2Digs - convert byte to 2 decimal ASCII digits. Defined in WIN31/APPS/CALENDAR/CAL2.C lines 202 to 210 in the calendar module of WIN31-docs."
keywords: ["ByteTo2Digs", "ByteTo2Digs", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/byteto2digs"
sidebar_label: "ByteTo2Digs"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "ByteTo2Digs function reference \u00b7 WIN31-docs", "name": "ByteTo2Digs", "description": "ByteTo2Digs - convert byte to 2 decimal ASCII digits. Defined in WIN31/APPS/CALENDAR/CAL2.C lines 202 to 210 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/byteto2digs", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "ByteTo2Digs", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/byteto2digs"}]}, {"@type": "SoftwareSourceCode", "name": "ByteTo2Digs", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L202-L210"}]}`}</script>
</Head>

# `ByteTo2Digs`

ByteTo2Digs - convert byte to 2 decimal ASCII digits.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L202-L210) |
| Line range | 202–210 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `8145830fc201155b…` |
| Symbol ID | `ByteTo2Digs-3d768a16` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L177), lines 177–177

## Signature

```c
VOID PASCAL ByteTo2Digs (b, pch) BYTE b; /* The byte to convert from binary to ASCII. */ char *pch; /* Pointer to output buffer (must be at least 2 chars long. */
```

## Full definition

```c
VOID PASCAL ByteTo2Digs (b, pch)
     BYTE b;             /* The byte to convert from binary to ASCII. */
     char *pch;          /* Pointer to output buffer (must be at least 2
                            chars long.
                          */
     {
     *pch++ = b / 10 + '0';
     *pch = b % 10 + '0';
     }
```

## Description

ByteTo2Digs - convert byte to 2 decimal ASCII digits. ****/

### Parameters

| Parameter | Notes |
| --- | --- |
| `b` | Declared as `b`. See the source comment above. |
| `pch` | Declared as `pch`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `b`, `pch`, `b`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| GetTimeSz | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L187) | 187 | call | confirmed |
| GetTimeSz | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L194) | 194 | call | confirmed |
| PaintMonth | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L280) | 280 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L177) | 177 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL2.C, line 187

     /* Convert the hours to ASCII. */
     ByteTo2Digs ((BYTE)wHour, sz);

     /* Change leading 0 to space if in 12 hour mode. */
```

```c
// File: WIN31/APPS/CALENDAR/CAL2.C, line 194

     /* Convert the minutes to ASCII. */
     ByteTo2Digs ((BYTE)(tm % 60), sz + 3);
#endif
     }
```

```c
// File: WIN31/APPS/CALENDAR/CALMONTH.C, line 280
                    {
                    cch = 2;
		    ByteTo2Digs (*pb & ~(MARK_BOX| TODAY), pch = rgch);

		    if (*pch == '0')
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 177
VOID PASCAL far DispTime (HDC);
int  PASCAL     GetTimeSz (TM, char *);
VOID PASCAL     ByteTo2Digs (BYTE, char *);
char * PASCAL   CopySz (char *, char *);
VOID PASCAL far DispDate (HDC, D3 *);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [CalPaint](/functions/calendar/calpaint) (`WIN31/APPS/CALENDAR/CAL2.C:31`)
- [DrawArrow](/functions/calendar/drawarrow) (`WIN31/APPS/CALENDAR/CAL2.C:105`)
- [DrawArrowBorder](/functions/calendar/drawarrowborder) (`WIN31/APPS/CALENDAR/CAL2.C:119`)
- [DispTime](/functions/calendar/disptime) (`WIN31/APPS/CALENDAR/CAL2.C:132`)
- [GetTimeSz](/functions/calendar/gettimesz) (`WIN31/APPS/CALENDAR/CAL2.C:153`)
- [CopySz](/functions/calendar/copysz) (`WIN31/APPS/CALENDAR/CAL2.C:217`)
- [DispDate](/functions/calendar/dispdate) (`WIN31/APPS/CALENDAR/CAL2.C:228`)
- [GetDateDisp](/functions/calendar/getdatedisp) (`WIN31/APPS/CALENDAR/CAL2.C:266`)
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
