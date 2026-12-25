---
title: "SetUpMonth function reference · WIN31-docs"
description: "SetUpMonth - Based on vd3Sel, set up the following: - vcDaysMonth - number of days in the month Defined in WIN31/APPS/CALENDAR/CALMONTH.C lines 61 to 99 in the"
keywords: ["SetUpMonth", "SetUpMonth", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/setupmonth"
sidebar_label: "SetUpMonth"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "SetUpMonth function reference \u00b7 WIN31-docs", "name": "SetUpMonth", "description": "SetUpMonth - Based on vd3Sel, set up the following: - vcDaysMonth - number of days in the month Defined in WIN31/APPS/CALENDAR/CALMONTH.C lines 61 to 99 in the", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/setupmonth", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "SetUpMonth", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/setupmonth"}]}, {"@type": "SoftwareSourceCode", "name": "SetUpMonth", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L61-L99"}]}`}</script>
</Head>

# `SetUpMonth`

SetUpMonth - Based on vd3Sel, set up the following: - vcDaysMonth - number of days in the month being displayed.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L61-L99) |
| Line range | 61–99 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `fa6687ffb0df9d66…` |
| Symbol ID | `SetUpMonth-1022fe14` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L206), lines 206–206

## Signature

```c
VOID PASCAL SetUpMonth ()
```

## Full definition

```c
VOID PASCAL SetUpMonth ()
     {
     WORD wDay;
     int  *pb;		      /* changed from BYTE to int */
     D3   d3Temp;
     int i;

     for (i=0; i< CBMONTHARRAY;i++)
	vrgbMonth[i]=0;

    /* FillBuf (vrgbMonth, CBMONTHARRAY*sizeof(int), 0);  */

     /* Set up the count of days in the month. */
     vcDaysMonth = CDaysMonth (&vd3Sel);

     /* Get the weekday of the the first day of the month. */
     d3Temp = vd3Sel;
     d3Temp.wDay = 0;
     vwWeekdayFirst = GetWeekday (&d3Temp);

     /* Calculate the number of weeks we will need to display. */
     vcWeeksMonth = (vwWeekdayFirst + 6 + vcDaysMonth) / 7;

     /* Fill in the days. */
     pb = vrgbMonth + vwWeekdayFirst;

     for (wDay = 1; wDay <= vcDaysMonth; wDay++)
       /* *pb++ = (BYTE)wDay;	 */
          *pb++ = wDay;

     /* Set the TODAY bit of the appropriate day if today
        is in this month.
      */
     if (vd3Cur.wMonth == vd3Sel.wMonth && vd3Cur.wYear == vd3Sel.wYear)
          vrgbMonth [vwWeekdayFirst + vd3Cur.wDay] |= TODAY;

     /* Set the marked bits for the marked days in this month. */
     GetMarkedDays ();
     }
```

## Description

SetUpMonth - Based on vd3Sel, set up the following: - vcDaysMonth - number of days in the month being displayed. - vcWeeksMonth - the number of weeks needed to display the month (4, 5, or 6). - vrgbMonth - the array of days. 0's indicate unused entries. ***/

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
- Calls detected in the body (see Calls section): `cdaysmonth`, `getweekday`, `getmarkeddays`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| SwitchToDate | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L108) | 108 | call | confirmed |
| UpdateMonth | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L93) | 93 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L206) | 206 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 108
	  vd3Sel = *pd3;
	  if (fNewMonth)
	       SetUpMonth ();
	  }

```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 93
          SetScrollPos(vhwnd2B, SB_VERT, vd3Sel.wYear*12+vd3Sel.wMonth, TRUE);

          SetUpMonth ();
          InvalidateMonth ();
	  UpdateWindow (vhwnd0);   /* changed from vhwnd2B to fix scrollbar
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 206
WORD PASCAL     GetWeekday (D3 *);
int  PASCAL     CDaysMonth (D3 *);
VOID PASCAL     SetUpMonth (VOID);
VOID PASCAL     BuildMonthGrid (VOID);
VOID PASCAL     PaintMonthGrid (HDC);
```

## Calls

- [CDaysMonth](/functions/calendar/cdaysmonth) — `int PASCAL CDaysMonth (pd3) D3 *pd3;`
- [GetMarkedDays](/functions/calendar/getmarkeddays) — `VOID PASCAL GetMarkedDays ()`
- [GetWeekday](/functions/calendar/getweekday) — `WORD PASCAL GetWeekday (pd3) D3 *pd3;`

## Related

- [GetWeekday](/functions/calendar/getweekday) (`WIN31/APPS/CALENDAR/CALMONTH.C:22`)
- [CDaysMonth](/functions/calendar/cdaysmonth) (`WIN31/APPS/CALENDAR/CALMONTH.C:36`)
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
- [GetMarkedDays](/functions/calendar/getmarkeddays) (`WIN31/APPS/CALENDAR/CALMONTH.C:540`)
- [MonthMode](/functions/calendar/monthmode) (`WIN31/APPS/CALENDAR/CALMONTH.C:580`)
