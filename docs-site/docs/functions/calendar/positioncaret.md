---
title: "PositionCaret function reference · WIN31-docs"
description: "PositionCaret */ Defined in WIN31/APPS/CALENDAR/CALMONTH.C lines 425 to 439 in the calendar module of WIN31-docs. Signature VOID PASCAL PositionCaret ()."
keywords: ["PositionCaret", "PositionCaret", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/positioncaret"
sidebar_label: "PositionCaret"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "PositionCaret function reference \u00b7 WIN31-docs", "name": "PositionCaret", "description": "PositionCaret */ Defined in WIN31/APPS/CALENDAR/CALMONTH.C lines 425 to 439 in the calendar module of WIN31-docs. Signature VOID PASCAL PositionCaret ().", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/positioncaret", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "PositionCaret", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/positioncaret"}]}, {"@type": "SoftwareSourceCode", "name": "PositionCaret", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L425-L439"}]}`}</script>
</Head>

# `PositionCaret`

PositionCaret */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L425-L439) |
| Line range | 425–439 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `4869ea3ab5c1a389…` |
| Symbol ID | `PositionCaret-7ad0d525` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L213), lines 213–213

## Signature

```c
VOID PASCAL PositionCaret ()
```

## Full definition

```c
VOID PASCAL PositionCaret ()
     {
     RECT rect;
     int xcoCaret;
     int ycoCaret;

     MapDayToRect (vd3Sel.wDay, &rect);

     /* Center the caret horizontally (it is 2 * vcxFont wide),
        and put it just above the bottom of the date box.
      */
     xcoCaret = (rect.left + rect.right) / 2 - vcxFont;
     ycoCaret = rect.bottom - vcyBorder;
     SetCaretPos (xcoCaret, ycoCaret);
     }
```

## Description

PositionCaret */

### Parameters

This function declares no parameters.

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `wDay`, `wDay`.
- Calls detected in the body (see Calls section): `mapdaytorect`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L557) | 557 | call | confirmed |
| MoveSelCurMonth | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L392) | 392 | call | confirmed |
| PaintMonth | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L305) | 305 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L213) | 213 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 557

		    /* Position the caret to the selected day. */
		    PositionCaret ();

		    /* Make the caret visible. */
```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 392


          PositionCaret ();
          SetNotesEc ();
          }
```

```c
// File: WIN31/APPS/CALENDAR/CALMONTH.C, line 305
     /* Don't mess with the caret position if the notes have the focus. */
     if (vhwndFocus == vhwnd2B)
	  PositionCaret ();
     }

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 213
VOID PASCAL     ShowToday (HDC, int, int, int);
VOID PASCAL     InvertDay (HDC, WORD);
VOID PASCAL     PositionCaret (VOID);
VOID PASCAL     MapDayToRect (WORD, RECT *);
BOOL PASCAL     FMapCoToIGrid (int, int *, int, int *);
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
- [InvertDay](/functions/calendar/invertday) (`WIN31/APPS/CALENDAR/CALMONTH.C:408`)
- [MapDayToRect](/functions/calendar/mapdaytorect) (`WIN31/APPS/CALENDAR/CALMONTH.C:445`)
- [FMapCoToIGrid](/functions/calendar/fmapcotoigrid) (`WIN31/APPS/CALENDAR/CALMONTH.C:474`)
- [DtFromPd3](/functions/calendar/dtfrompd3) (`WIN31/APPS/CALENDAR/CALMONTH.C:505`)
- [GetMarkedDays](/functions/calendar/getmarkeddays) (`WIN31/APPS/CALENDAR/CALMONTH.C:540`)
- [MonthMode](/functions/calendar/monthmode) (`WIN31/APPS/CALENDAR/CALMONTH.C:580`)
