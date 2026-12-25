---
title: "FMapCoToIGrid function reference · WIN31-docs"
description: "FMapCoToIGrid */ Defined in WIN31/APPS/CALENDAR/CALMONTH.C lines 474 to 498 in the calendar module of WIN31-docs. Signature BOOL PASCAL FMapCoToIGrid (co, pco"
keywords: ["FMapCoToIGrid", "FMapCoToIGrid", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fmapcotoigrid"
sidebar_label: "FMapCoToIGrid"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FMapCoToIGrid function reference \u00b7 WIN31-docs", "name": "FMapCoToIGrid", "description": "FMapCoToIGrid */ Defined in WIN31/APPS/CALENDAR/CALMONTH.C lines 474 to 498 in the calendar module of WIN31-docs. Signature BOOL PASCAL FMapCoToIGrid (co, pco", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fmapcotoigrid", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FMapCoToIGrid", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fmapcotoigrid"}]}, {"@type": "SoftwareSourceCode", "name": "FMapCoToIGrid", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L474-L498"}]}`}</script>
</Head>

# `FMapCoToIGrid`

FMapCoToIGrid */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L474-L498) |
| Line range | 474–498 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `19cfb953cfc83a92…` |
| Symbol ID | `FMapCoToIGrid-6e866031` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L215), lines 215–215

## Signature

```c
BOOL PASCAL FMapCoToIGrid (co, pco, cco, pico) int co; /* INPUT - the coordinate to map. */ int *pco; /* INPUT - Coordinates of the grid. */ int cco; /* INPUT - Count of coordinates in the grid. */ int *pico; /* OUTPUT - the index of the grid coordinate. */
```

## Full definition

```c
BOOL PASCAL FMapCoToIGrid (co, pco, cco, pico)
     int  co;            /* INPUT - the coordinate to map. */
     int  *pco;          /* INPUT - Coordinates of the grid. */
     int  cco;           /* INPUT - Count of coordinates in the grid. */
     int  *pico;         /* OUTPUT - the index of the grid coordinate. */
     {
     /* Note - by using co >= *pco in the loop control, we map the
        the leftmost pixel of the calendar to the first column and
        the topmost pixel to the first row.  Then, because inside
        the loop we use co <= *++pco, the rightmost and bottommost
        pixels get mapped to the last column and bottom row.
        A click on the border between two adjacent date boxes is
        mapped to the one to the right (for vertical borders),
        or bottom (for horizontal borders).
     */

     for (*pico = 0; *pico < cco && co >= *pco; (*pico)++)
          {
          if (co <= *++pco)
               return (TRUE);
          }

     return (FALSE);

     }
```

## Description

FMapCoToIGrid */

### Parameters

| Parameter | Notes |
| --- | --- |
| `co` | Declared as `co`. See the source comment above. |
| `pco` | Declared as `pco`. See the source comment above. |
| `cco` | Declared as `cco`. See the source comment above. |
| `pico` | Declared as `pico`. See the source comment above. |

### Returns

Returns a value of the declared type `BOOL`.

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `co`, `pco`, `cco`, `pico`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| MouseSelectDay | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L119) | 119 | call | confirmed |
| MouseSelectDay | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L120) | 120 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L215) | 215 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 119
     int  ixco, iyco, irgb;

     if (FMapCoToIGrid (point.x, vrgxcoGrid, 7, &ixco) &&
          FMapCoToIGrid (point.y, vrgycoGrid, vcWeeksMonth, &iyco) &&
          vrgbMonth [irgb = 7 * iyco + ixco +7*vmScrollPos + hmScrollPos]
```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 120

     if (FMapCoToIGrid (point.x, vrgxcoGrid, 7, &ixco) &&
          FMapCoToIGrid (point.y, vrgycoGrid, vcWeeksMonth, &iyco) &&
          vrgbMonth [irgb = 7 * iyco + ixco +7*vmScrollPos + hmScrollPos]
          != 0)
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 215
VOID PASCAL     PositionCaret (VOID);
VOID PASCAL     MapDayToRect (WORD, RECT *);
BOOL PASCAL     FMapCoToIGrid (int, int *, int, int *);
DT PASCAL far   DtFromPd3 (D3 *);
VOID PASCAL     GetMarkedDays (VOID);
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
- [ShowToday](/functions/calendar/showtoday) (`WIN31/APPS/CALENDAR/CALMONTH.C:394`)
- [InvertDay](/functions/calendar/invertday) (`WIN31/APPS/CALENDAR/CALMONTH.C:408`)
- [PositionCaret](/functions/calendar/positioncaret) (`WIN31/APPS/CALENDAR/CALMONTH.C:425`)
- [MapDayToRect](/functions/calendar/mapdaytorect) (`WIN31/APPS/CALENDAR/CALMONTH.C:445`)
- [DtFromPd3](/functions/calendar/dtfrompd3) (`WIN31/APPS/CALENDAR/CALMONTH.C:505`)
- [GetMarkedDays](/functions/calendar/getmarkeddays) (`WIN31/APPS/CALENDAR/CALMONTH.C:540`)
- [MonthMode](/functions/calendar/monthmode) (`WIN31/APPS/CALENDAR/CALMONTH.C:580`)
