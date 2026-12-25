---
title: "MapDayToRect function reference · WIN31-docs"
description: "MapDayToRect */ Defined in WIN31/APPS/CALENDAR/CALMONTH.C lines 445 to 467 in the calendar module of WIN31-docs. Signature VOID PASCAL MapDayToRect (wDay"
keywords: ["MapDayToRect", "MapDayToRect", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/mapdaytorect"
sidebar_label: "MapDayToRect"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "MapDayToRect function reference \u00b7 WIN31-docs", "name": "MapDayToRect", "description": "MapDayToRect */ Defined in WIN31/APPS/CALENDAR/CALMONTH.C lines 445 to 467 in the calendar module of WIN31-docs. Signature VOID PASCAL MapDayToRect (wDay", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/mapdaytorect", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "MapDayToRect", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/mapdaytorect"}]}, {"@type": "SoftwareSourceCode", "name": "MapDayToRect", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L445-L467"}]}`}</script>
</Head>

# `MapDayToRect`

MapDayToRect */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L445-L467) |
| Line range | 445–467 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `e861efe8acb5bc2b…` |
| Symbol ID | `MapDayToRect-d9303e42` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L214), lines 214–214

## Signature

```c
VOID PASCAL MapDayToRect (wDay, prect) WORD wDay; RECT *prect;
```

## Full definition

```c
VOID PASCAL MapDayToRect (wDay, prect)
     WORD wDay;
     RECT *prect;
     {
     int  ixco;
     int  iyco;
     int  irgb;

     ixco = (irgb = vwWeekdayFirst + wDay - vmScrollPos*7 - hmScrollPos)%7 ;
     iyco = irgb / 7;
     if ((ixco < 0)||(ixco > 6)||(iyco < 0) ||(iyco > vcWeeksMonth))
         {
         prect->left = prect->right = 0;
         prect->top = prect->bottom = 0;
         }
     else
         {
         prect -> left = vrgxcoGrid [ixco] + vcxBorder;
         prect -> right = vrgxcoGrid [ixco + 1 ];
         prect -> top = vrgycoGrid [iyco] + vcyBorder;
         prect -> bottom = vrgycoGrid [iyco + 1];
         }
     }
```

## Description

MapDayToRect */

### Parameters

| Parameter | Notes |
| --- | --- |
| `wDay` | Declared as `wDay`. See the source comment above. |
| `prect` | Declared as `prect`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `wDay`, `wDay`, `prect`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CmdMark | [WIN31/APPS/CALENDAR/CALMARK.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMARK.C#L62) | 62 | call | confirmed |
| InvertDay | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L416) | 416 | call | confirmed |
| PositionCaret | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L431) | 431 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L214) | 214 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALMARK.C, line 62
     if (!vfDayMode)
          {
          MapDayToRect (vd3Sel.wDay, &rect);
          InvalidateRect (vhwnd2B, (LPRECT)&rect, TRUE);
          }
```

```c
// File: WIN31/APPS/CALENDAR/CALMONTH.C, line 416
     int ycoCaret;

     MapDayToRect (wDay, &rect);
     InvertRect (hDC, (LPRECT)&rect);
     }
```

```c
// File: WIN31/APPS/CALENDAR/CALMONTH.C, line 431
     int ycoCaret;

     MapDayToRect (vd3Sel.wDay, &rect);

     /* Center the caret horizontally (it is 2 * vcxFont wide),
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 214
VOID PASCAL     InvertDay (HDC, WORD);
VOID PASCAL     PositionCaret (VOID);
VOID PASCAL     MapDayToRect (WORD, RECT *);
BOOL PASCAL     FMapCoToIGrid (int, int *, int, int *);
DT PASCAL far   DtFromPd3 (D3 *);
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
- [FMapCoToIGrid](/functions/calendar/fmapcotoigrid) (`WIN31/APPS/CALENDAR/CALMONTH.C:474`)
- [DtFromPd3](/functions/calendar/dtfrompd3) (`WIN31/APPS/CALENDAR/CALMONTH.C:505`)
- [GetMarkedDays](/functions/calendar/getmarkeddays) (`WIN31/APPS/CALENDAR/CALMONTH.C:540`)
- [MonthMode](/functions/calendar/monthmode) (`WIN31/APPS/CALENDAR/CALMONTH.C:580`)
