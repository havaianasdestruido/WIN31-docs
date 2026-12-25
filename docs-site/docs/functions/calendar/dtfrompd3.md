---
title: "DtFromPd3 function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALMONTH.C, lines 505–532. Defined in WIN31/APPS/CALENDAR/CALMONTH.C lines 505 to 532 in the calendar module of"
keywords: ["DtFromPd3", "DtFromPd3", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/dtfrompd3"
sidebar_label: "DtFromPd3"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "DtFromPd3 function reference \u00b7 WIN31-docs", "name": "DtFromPd3", "description": "Function defined in WIN31/APPS/CALENDAR/CALMONTH.C, lines 505\u2013532. Defined in WIN31/APPS/CALENDAR/CALMONTH.C lines 505 to 532 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/dtfrompd3", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "DtFromPd3", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/dtfrompd3"}]}, {"@type": "SoftwareSourceCode", "name": "DtFromPd3", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L505-L532"}]}`}</script>
</Head>

# `DtFromPd3`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALMONTH.C, lines 505–532.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L505-L532) |
| Line range | 505–532 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `4c656861490d5749…` |
| Symbol ID | `DtFromPd3-5a6bb678` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L216), lines 216–216

## Signature

```c
DT PASCAL far DtFromPd3 (pd3) D3 *pd3;
```

## Full definition

```c
DT   PASCAL far DtFromPd3 (pd3)
     D3   *pd3;
     {
     static int cDaysAccum [12] =
      {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};

     DT   dt;

     dt = (pd3 -> wYear) * 365;

     /* Add in the days for the preceding leap years. */
     if (pd3 -> wYear != 0)
          dt += 1 + (pd3 -> wYear - 1) / 4;

     /* Add in the days for the full months before the current one. */
     dt += cDaysAccum [pd3 -> wMonth];

     /* If this is a leap year and the current month is beyond February,
        add in an extra day.
     */
     if (pd3 -> wYear % 4 == 0 && pd3 -> wMonth > MONTHFEB)
          dt++;

     /* Add in the days of the current month (prior to the current one). */
     dt += pd3 -> wDay;

     return (dt);
     }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `pd3` | Declared in the signature as `pd3`. No further role is stated in the source comments. |

### Returns

Returns a value of the declared type `DT PASCAL far`.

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

- Summary marked **Inferred** from the file header/signature only — no descriptive comment precedes this definition.
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `pd3`, `pd3`, `wDay`, `wDay`, `pd3`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L226) | 226 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L246) | 246 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L314) | 314 | call | confirmed |
| SwitchToDate | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L102) | 102 | call | confirmed |
| Reconnect | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L495) | 495 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L566) | 566 | call | confirmed |
| CalTimer | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L228) | 228 | call | confirmed |
| CmdMark | [WIN31/APPS/CALENDAR/CALMARK.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMARK.C#L42) | 42 | call | confirmed |
| FFetchTargetDate | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L464) | 464 | call | confirmed |
| GetWeekday | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L26) | 26 | call | confirmed |
| GetMarkedDays | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L552) | 552 | call | confirmed |
| GetRangeOfDates | [WIN31/APPS/CALENDAR/CALREM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L90) | 90 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L216) | 216 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 226
               if (vfDayMode)
                    {
                    if ((dt = DtFromPd3 (&vd3Sel)) != DTFIRST)
                         {
                         GetD3FromDt (--dt, &vd3To);
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 246
               if (vfDayMode)
                    {
                    if ((dt = DtFromPd3 (&vd3Sel)) != DTLAST)
                         {
                         GetD3FromDt (++dt, &vd3To);
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 314

	  case IDCM_MARK:
	       dt = DtFromPd3(&vd3Sel);    /* fetch selected day */
	       FSearchTdd (dt, &itdd);
	       pdd = TddLock() + itdd;
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 102
     register BOOL fNewMonth;

     if (FGetDateDr (DtFromPd3 (pd3)))
	  {
	  fNewMonth = vd3Sel.wMonth != pd3 -> wMonth
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 495
     */
     hwndFocus = GetFocus();
     FGetDateDr (DtFromPd3 (&vd3Sel));
     CalSetFocus(hwndFocus);
     }
```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 566
     /* Fetch the current date and time. */
     ReadClock(&vd3Cur, &vftCur.tm);
     vftCur.dt = DtFromPd3 (&vd3Cur);

     /* Set up the timer event for updating the time and date. */
```

```c
// File: WIN31/APPS/CALENDAR/CALMAIN.C, line 228
           DispTime (hDC);

           if ((dtNew = DtFromPd3 (&d3New)) != vftCur.dt)
                {
                vftCur.dt = dtNew;
```

```c
// File: WIN31/APPS/CALENDAR/CALMARK.C, line 42
        return result of FSearchTdd.
     */
     dt = DtFromPd3 (&vd3Sel);
     FSearchTdd (dt, &itdd);

```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 464
     */
     hwndFocus = GetFocus ();
     fOk = FGetDateDr (DtFromPd3 (&vd3To));
     CalSetFocus (hwndFocus);
     return (fOk);
```

```c
// File: WIN31/APPS/CALENDAR/CALMONTH.C, line 26
     {
     /* Add 2 since January 1, 1980 was a Tuesday. */
     return ((DtFromPd3 (pd3) + 2) % 7);
     }

```

```c
// File: WIN31/APPS/CALENDAR/CALMONTH.C, line 552
     d3Temp = vd3Sel;
     d3Temp.wDay = 0;
     dtMax = (dtFirst = DtFromPd3 (&d3Temp)) + vcDaysMonth;

     /* Look for the first day of the month.  If it's found, itdd will
```

```c
// File: WIN31/APPS/CALENDAR/CALREM.C, line 90
     if (FD3FromDateSz (szDateFrom, &d3From) == 0
      && FD3FromDateSz (szDateTo, &vd3To) == 0
      && (vdtFrom = DtFromPd3 (&d3From)) <= (vdtTo = DtFromPd3 (&vd3To)))
          {
          /* Get the index of the first date in the range.  Note that if the
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 216
VOID PASCAL     MapDayToRect (WORD, RECT *);
BOOL PASCAL     FMapCoToIGrid (int, int *, int, int *);
DT PASCAL far   DtFromPd3 (D3 *);
VOID PASCAL     GetMarkedDays (VOID);
VOID PASCAL     MonthMode (VOID);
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
- [FMapCoToIGrid](/functions/calendar/fmapcotoigrid) (`WIN31/APPS/CALENDAR/CALMONTH.C:474`)
- [GetMarkedDays](/functions/calendar/getmarkeddays) (`WIN31/APPS/CALENDAR/CALMONTH.C:540`)
- [MonthMode](/functions/calendar/monthmode) (`WIN31/APPS/CALENDAR/CALMONTH.C:580`)
