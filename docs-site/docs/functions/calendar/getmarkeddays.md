---
title: "GetMarkedDays function reference · WIN31-docs"
description: "GetMarkedDays - set the marked bits in vrgbMonth for the days of the current month that are marked. Defined in WIN31/APPS/CALENDAR/CALMONTH.C lines 540 to 573"
keywords: ["GetMarkedDays", "GetMarkedDays", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/getmarkeddays"
sidebar_label: "GetMarkedDays"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "GetMarkedDays function reference \u00b7 WIN31-docs", "name": "GetMarkedDays", "description": "GetMarkedDays - set the marked bits in vrgbMonth for the days of the current month that are marked. Defined in WIN31/APPS/CALENDAR/CALMONTH.C lines 540 to 573", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/getmarkeddays", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "GetMarkedDays", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/getmarkeddays"}]}, {"@type": "SoftwareSourceCode", "name": "GetMarkedDays", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L540-L573"}]}`}</script>
</Head>

# `GetMarkedDays`

GetMarkedDays - set the marked bits in vrgbMonth for the days of the current month that are marked.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L540-L573) |
| Line range | 540–573 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `291b18fd0bf95fca…` |
| Symbol ID | `GetMarkedDays-049a8a47` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L217), lines 217–217

## Signature

```c
VOID PASCAL GetMarkedDays ()
```

## Full definition

```c
VOID PASCAL GetMarkedDays ()
     {
     D3   d3Temp;
     DT   dtFirst;       /* First day of month. */
     DT   dtMax;         /* Last day of month + 1. */
     DT   dtCur;         /* Day of month of current dd. */
     int  itdd;          /* Index into the tdd. */
     DD   *pdd;          /* Pointer into the tdd. */

     /* Get the DTs of the first and (last + 1) days of the month. */
     d3Temp = vd3Sel;
     d3Temp.wDay = 0;
     dtMax = (dtFirst = DtFromPd3 (&d3Temp)) + vcDaysMonth;

     /* Look for the first day of the month.  If it's found, itdd will
        be its index.  If it's not found, itdd will be the index of the
        first entry in the tdd that is beyond the first day of the month.
        In either case, this is the place where we start looking for marked
        days within the current month.
     */
     FSearchTdd (dtFirst, &itdd);

     /* Lock the tdd and looking at all dates in the current month,
        set their marked bits in vrgbMonth if they are marked in the
        tdd.
     */
     for (pdd = TddLock () + itdd;
      itdd < vcddUsed && (dtCur = pdd -> dt) < dtMax; pdd++, itdd++)
       /* set marked bits on each day */
          if (pdd -> fMarked)
	      vrgbMonth [vwWeekdayFirst + (dtCur - dtFirst)] |= pdd -> fMarked;

     TddUnlock ();
     }
```

## Description

GetMarkedDays - set the marked bits in vrgbMonth for the days of the current month that are marked. ***/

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
- Calls detected in the body (see Calls section): `dtfrompd3`, `fsearchtdd`, `tddlock`, `tddunlock`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| SetUpMonth | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L98) | 98 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L217) | 217 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALMONTH.C, line 98

     /* Set the marked bits for the marked days in this month. */
     GetMarkedDays ();
     }

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 217
BOOL PASCAL     FMapCoToIGrid (int, int *, int, int *);
DT PASCAL far   DtFromPd3 (D3 *);
VOID PASCAL     GetMarkedDays (VOID);
VOID PASCAL     MonthMode (VOID);

```

## Calls

- [DtFromPd3](/functions/calendar/dtfrompd3) — `DT PASCAL far DtFromPd3 (pd3) D3 *pd3;`
- [FSearchTdd](/functions/calendar/fsearchtdd) — `BOOL PASCAL FSearchTdd (dt, pitdd) DT dt; /* Input - Date to search for. */ int *pitdd; /* Output - index of match or insertion point if no match. */`
- [TddLock](/functions/calendar/tddlock) — `DD * PASCAL TddLock ()`
- [TddUnlock](/functions/calendar/tddunlock) — `VOID PASCAL TddUnlock ()`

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
- [FMapCoToIGrid](/functions/calendar/fmapcotoigrid) (`WIN31/APPS/CALENDAR/CALMONTH.C:474`)
- [DtFromPd3](/functions/calendar/dtfrompd3) (`WIN31/APPS/CALENDAR/CALMONTH.C:505`)
- [MonthMode](/functions/calendar/monthmode) (`WIN31/APPS/CALENDAR/CALMONTH.C:580`)
