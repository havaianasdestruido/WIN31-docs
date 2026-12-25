---
title: "PaintMonthGrid function reference · WIN31-docs"
description: "PaintMonthGrid - Paint the grid for the monthly calendar display. Defined in WIN31/APPS/CALENDAR/CALMONTH.C lines 161 to 180 in the calendar module of"
keywords: ["PaintMonthGrid", "PaintMonthGrid", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/paintmonthgrid"
sidebar_label: "PaintMonthGrid"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "PaintMonthGrid function reference \u00b7 WIN31-docs", "name": "PaintMonthGrid", "description": "PaintMonthGrid - Paint the grid for the monthly calendar display. Defined in WIN31/APPS/CALENDAR/CALMONTH.C lines 161 to 180 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/paintmonthgrid", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "PaintMonthGrid", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/paintmonthgrid"}]}, {"@type": "SoftwareSourceCode", "name": "PaintMonthGrid", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L161-L180"}]}`}</script>
</Head>

# `PaintMonthGrid`

PaintMonthGrid - Paint the grid for the monthly calendar display.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L161-L180) |
| Line range | 161–180 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `f3244c2039ee2b09…` |
| Symbol ID | `PaintMonthGrid-1f42de6a` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L208), lines 208–208

## Signature

```c
VOID PASCAL PaintMonthGrid (hDC) HDC hDC;
```

## Full definition

```c
VOID PASCAL PaintMonthGrid (hDC)
     HDC  hDC;
     {
     int  *pcoCur;
     int  *pcoMax;

     BuildMonthGrid ();

     /* Draw the horizontal lines. */

     pcoCur = vrgycoGrid;
     for (pcoMax = pcoCur+vcWeeksMonth; pcoCur < pcoMax; pcoCur++)
	  PatBlt (hDC, 0, *pcoCur, vcxWnd2B + vcxVScrollBar, vcyBorder, PATCOPY);

     /* Draw the vertical lines. */
     pcoCur = vrgxcoGrid + 1;
     for (pcoMax = pcoCur+6; pcoCur < pcoMax; pcoCur++)
         PatBlt(hDC, *pcoCur, vcyWnd2BTop, vcxBorder, vcyWnd2BBot + vcyHScrollBar, PATCOPY);

     }
```

## Description

PaintMonthGrid - Paint the grid for the monthly calendar display. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `hDC` | Declared as `hDC`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `hDC`, `hDC`, `hDC`, `hDC`, `hDC`.
- Calls detected in the body (see Calls section): `buildmonthgrid`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalPaint | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L92) | 92 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L208) | 208 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL2.C, line 92
          else
               {
               PaintMonthGrid (hDC);
               PaintMonth (hDC);
               }
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 208
VOID PASCAL     SetUpMonth (VOID);
VOID PASCAL     BuildMonthGrid (VOID);
VOID PASCAL     PaintMonthGrid (HDC);
VOID PASCAL     PaintMonth (HDC);
VOID PASCAL     DrawMark (HDC, int, int, int, int);
```

## Calls

- [BuildMonthGrid](/functions/calendar/buildmonthgrid) — `VOID PASCAL BuildMonthGrid ()`

## Related

- [GetWeekday](/functions/calendar/getweekday) (`WIN31/APPS/CALENDAR/CALMONTH.C:22`)
- [CDaysMonth](/functions/calendar/cdaysmonth) (`WIN31/APPS/CALENDAR/CALMONTH.C:36`)
- [SetUpMonth](/functions/calendar/setupmonth) (`WIN31/APPS/CALENDAR/CALMONTH.C:61`)
- [BuildMonthGrid](/functions/calendar/buildmonthgrid) (`WIN31/APPS/CALENDAR/CALMONTH.C:105`)
- [PaintMonth](/functions/calendar/paintmonth) (`WIN31/APPS/CALENDAR/CALMONTH.C:186`)
- [DrawMark](/functions/calendar/drawmark) (`WIN31/APPS/CALENDAR/CALMONTH.C:333`)
- [ShowToday](/functions/calendar/showtoday) (`WIN31/APPS/CALENDAR/CALMONTH.C:394`)
- [InvertDay](/functions/calendar/invertday) (`WIN31/APPS/CALENDAR/CALMONTH.C:408`)
- [PositionCaret](/functions/calendar/positioncaret) (`WIN31/APPS/CALENDAR/CALMONTH.C:425`)
- [MapDayToRect](/functions/calendar/mapdaytorect) (`WIN31/APPS/CALENDAR/CALMONTH.C:445`)
- [FMapCoToIGrid](/functions/calendar/fmapcotoigrid) (`WIN31/APPS/CALENDAR/CALMONTH.C:474`)
- [DtFromPd3](/functions/calendar/dtfrompd3) (`WIN31/APPS/CALENDAR/CALMONTH.C:505`)
- [GetMarkedDays](/functions/calendar/getmarkeddays) (`WIN31/APPS/CALENDAR/CALMONTH.C:540`)
- [MonthMode](/functions/calendar/monthmode) (`WIN31/APPS/CALENDAR/CALMONTH.C:580`)
