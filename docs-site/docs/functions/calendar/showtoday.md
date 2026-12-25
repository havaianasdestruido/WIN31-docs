---
title: "ShowToday function reference · WIN31-docs"
description: "ShowToday */ Defined in WIN31/APPS/CALENDAR/CALMONTH.C lines 394 to 402 in the calendar module of WIN31-docs. Signature VOID PASCAL ShowToday (hDC, xcoBox"
keywords: ["ShowToday", "ShowToday", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/showtoday"
sidebar_label: "ShowToday"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "ShowToday function reference \u00b7 WIN31-docs", "name": "ShowToday", "description": "ShowToday */ Defined in WIN31/APPS/CALENDAR/CALMONTH.C lines 394 to 402 in the calendar module of WIN31-docs. Signature VOID PASCAL ShowToday (hDC, xcoBox", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/showtoday", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "ShowToday", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/showtoday"}]}, {"@type": "SoftwareSourceCode", "name": "ShowToday", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L394-L402"}]}`}</script>
</Head>

# `ShowToday`

ShowToday */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L394-L402) |
| Line range | 394–402 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `a9f9a6a1dde97c5c…` |
| Symbol ID | `ShowToday-205346ab` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L211), lines 211–211

## Signature

```c
VOID PASCAL ShowToday (hDC, xcoBox, ycoText, dx) HDC hDC; int xcoBox; int ycoText; int dx;
```

## Full definition

```c
VOID PASCAL ShowToday (hDC, xcoBox, ycoText, dx)
     HDC  hDC;
     int  xcoBox;
     int  ycoText;
     int  dx;
     {
     TextOut (hDC, xcoBox + 1, ycoText, (LPSTR)">", 1);
     TextOut (hDC, xcoBox + dx - vcxFont - 2, ycoText, (LPSTR)"<", 1);
     }
```

## Description

ShowToday */

### Parameters

| Parameter | Notes |
| --- | --- |
| `hDC` | Declared as `hDC`. See the source comment above. |
| `xcoBox` | Declared as `xcoBox`. See the source comment above. |
| `ycoText` | Declared as `ycoText`. See the source comment above. |
| `dx` | Declared as `dx`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `hDC`, `hDC`, `hDC`, `xcoBox`, `ycoText`, `dx`, `hDC`, `xcoBox`, `ycoText`, `dx`, `hDC`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| PaintMonth | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L295) | 295 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L211) | 211 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALMONTH.C, line 295

		    if (*pb & TODAY)
			 ShowToday (hDC, xcoBox, ycoText, dx);

                    TextOut (hDC, xcoText, ycoText, (LPSTR)pch, cch);
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 211
VOID PASCAL     PaintMonth (HDC);
VOID PASCAL     DrawMark (HDC, int, int, int, int);
VOID PASCAL     ShowToday (HDC, int, int, int);
VOID PASCAL     InvertDay (HDC, WORD);
VOID PASCAL     PositionCaret (VOID);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [GetWeekday](/functions/calendar/getweekday) (`WIN31/APPS/CALENDAR/CALMONTH.C:22`)
- [CDaysMonth](/functions/calendar/cdaysmonth) (`WIN31/APPS/CALENDAR/CALMONTH.C:36`)
- [SetUpMonth](/functions/calendar/setupmonth) (`WIN31/APPS/CALENDAR/CALMONTH.C:61`)
- [BuildMonthGrid](/functions/calendar/buildmonthgrid) (`WIN31/APPS/CALENDAR/CALMONTH.C:105`)
- [PaintMonthGrid](/functions/calendar/paintmonthgrid) (`WIN31/APPS/CALENDAR/CALMONTH.C:161`)
- [PaintMonth](/functions/calendar/paintmonth) (`WIN31/APPS/CALENDAR/CALMONTH.C:186`)
- [DrawMark](/functions/calendar/drawmark) (`WIN31/APPS/CALENDAR/CALMONTH.C:333`)
- [InvertDay](/functions/calendar/invertday) (`WIN31/APPS/CALENDAR/CALMONTH.C:408`)
- [PositionCaret](/functions/calendar/positioncaret) (`WIN31/APPS/CALENDAR/CALMONTH.C:425`)
- [MapDayToRect](/functions/calendar/mapdaytorect) (`WIN31/APPS/CALENDAR/CALMONTH.C:445`)
- [FMapCoToIGrid](/functions/calendar/fmapcotoigrid) (`WIN31/APPS/CALENDAR/CALMONTH.C:474`)
- [DtFromPd3](/functions/calendar/dtfrompd3) (`WIN31/APPS/CALENDAR/CALMONTH.C:505`)
- [GetMarkedDays](/functions/calendar/getmarkeddays) (`WIN31/APPS/CALENDAR/CALMONTH.C:540`)
- [MonthMode](/functions/calendar/monthmode) (`WIN31/APPS/CALENDAR/CALMONTH.C:580`)
