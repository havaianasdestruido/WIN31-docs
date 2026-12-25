---
title: "InvertDay function reference · WIN31-docs"
description: "InvertDay - Invert the specified day. Defined in WIN31/APPS/CALENDAR/CALMONTH.C lines 408 to 418 in the calendar module of WIN31-docs."
keywords: ["InvertDay", "InvertDay", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/invertday"
sidebar_label: "InvertDay"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "InvertDay function reference \u00b7 WIN31-docs", "name": "InvertDay", "description": "InvertDay - Invert the specified day. Defined in WIN31/APPS/CALENDAR/CALMONTH.C lines 408 to 418 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/invertday", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "InvertDay", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/invertday"}]}, {"@type": "SoftwareSourceCode", "name": "InvertDay", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L408-L418"}]}`}</script>
</Head>

# `InvertDay`

InvertDay - Invert the specified day.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L408-L418) |
| Line range | 408–418 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `08f9b7c8866f5033…` |
| Symbol ID | `InvertDay-51d66276` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L212), lines 212–212

## Signature

```c
VOID PASCAL InvertDay (hDC, wDay) HDC hDC; WORD wDay;
```

## Full definition

```c
VOID PASCAL InvertDay (hDC, wDay)
     HDC  hDC;
     WORD wDay;
     {
     RECT rect;
     int xcoCaret;
     int ycoCaret;

     MapDayToRect (wDay, &rect);
     InvertRect (hDC, (LPRECT)&rect);
     }
```

## Description

InvertDay - Invert the specified day. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `hDC` | Declared as `hDC`. See the source comment above. |
| `wDay` | Declared as `wDay`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `hDC`, `hDC`, `hDC`, `hDC`, `hDC`, `wDay`, `wDay`.
- Calls detected in the body (see Calls section): `mapdaytorect`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| MoveSelCurMonth | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L383) | 383 | call | confirmed |
| MoveSelCurMonth | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L384) | 384 | call | confirmed |
| PaintMonth | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L302) | 302 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L212) | 212 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 383
          {
          hDC = CalGetDC (vhwnd2B);
          InvertDay (hDC, vd3Sel.wDay);
          InvertDay (hDC, vwDaySticky = vd3Sel.wDay = wDaySel);
          ReleaseDC (vhwnd2B, hDC);
```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 384
          hDC = CalGetDC (vhwnd2B);
          InvertDay (hDC, vd3Sel.wDay);
          InvertDay (hDC, vwDaySticky = vd3Sel.wDay = wDaySel);
          ReleaseDC (vhwnd2B, hDC);

```

```c
// File: WIN31/APPS/CALENDAR/CALMONTH.C, line 302
	  }

     InvertDay (hDC, vd3Sel.wDay);
     /* Don't mess with the caret position if the notes have the focus. */
     if (vhwndFocus == vhwnd2B)
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 212
VOID PASCAL     DrawMark (HDC, int, int, int, int);
VOID PASCAL     ShowToday (HDC, int, int, int);
VOID PASCAL     InvertDay (HDC, WORD);
VOID PASCAL     PositionCaret (VOID);
VOID PASCAL     MapDayToRect (WORD, RECT *);
```

## Calls

- [MapDayToRect](/functions/calendar/mapdaytorect) — `VOID PASCAL MapDayToRect (wDay, prect) WORD wDay; RECT *prect;`

## Related

- [GetWeekday](/functions/calendar/getweekday) (`WIN31/APPS/CALENDAR/CALMONTH.C:22`)
- [CDaysMonth](/functions/calendar/cdaysmonth) (`WIN31/APPS/CALENDAR/CALMONTH.C:36`)
- [SetUpMonth](/functions/calendar/setupmonth) (`WIN31/APPS/CALENDAR/CALMONTH.C:61`)
- [BuildMonthGrid](/functions/calendar/buildmonthgrid) (`WIN31/APPS/CALENDAR/CALMONTH.C:105`)
- [PaintMonthGrid](/functions/calendar/paintmonthgrid) (`WIN31/APPS/CALENDAR/CALMONTH.C:161`)
- [PaintMonth](/functions/calendar/paintmonth) (`WIN31/APPS/CALENDAR/CALMONTH.C:186`)
- [DrawMark](/functions/calendar/drawmark) (`WIN31/APPS/CALENDAR/CALMONTH.C:333`)
- [ShowToday](/functions/calendar/showtoday) (`WIN31/APPS/CALENDAR/CALMONTH.C:394`)
- [PositionCaret](/functions/calendar/positioncaret) (`WIN31/APPS/CALENDAR/CALMONTH.C:425`)
- [MapDayToRect](/functions/calendar/mapdaytorect) (`WIN31/APPS/CALENDAR/CALMONTH.C:445`)
- [FMapCoToIGrid](/functions/calendar/fmapcotoigrid) (`WIN31/APPS/CALENDAR/CALMONTH.C:474`)
- [DtFromPd3](/functions/calendar/dtfrompd3) (`WIN31/APPS/CALENDAR/CALMONTH.C:505`)
- [GetMarkedDays](/functions/calendar/getmarkeddays) (`WIN31/APPS/CALENDAR/CALMONTH.C:540`)
- [MonthMode](/functions/calendar/monthmode) (`WIN31/APPS/CALENDAR/CALMONTH.C:580`)
