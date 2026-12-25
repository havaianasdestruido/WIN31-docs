---
title: "FSearchTdd function reference · WIN31-docs"
description: "FSearchTdd - Search the tdd for the specified DT. Defined in WIN31/APPS/CALENDAR/CALTDD.C lines 48 to 115 in the calendar module of WIN31-docs."
keywords: ["FSearchTdd", "FSearchTdd", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fsearchtdd"
sidebar_label: "FSearchTdd"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FSearchTdd function reference \u00b7 WIN31-docs", "name": "FSearchTdd", "description": "FSearchTdd - Search the tdd for the specified DT. Defined in WIN31/APPS/CALENDAR/CALTDD.C lines 48 to 115 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fsearchtdd", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FSearchTdd", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fsearchtdd"}]}, {"@type": "SoftwareSourceCode", "name": "FSearchTdd", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L48-L115"}]}`}</script>
</Head>

# `FSearchTdd`

FSearchTdd - Search the tdd for the specified DT.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALTDD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L48-L115) |
| Line range | 48–115 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `e1973ebf694f19a2…` |
| Symbol ID | `FSearchTdd-b05d0c62` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L328), lines 328–328

## Signature

```c
BOOL PASCAL FSearchTdd (dt, pitdd) DT dt; /* Input - Date to search for. */ int *pitdd; /* Output - index of match or insertion point if no match. */
```

## Full definition

```c
BOOL PASCAL FSearchTdd (dt, pitdd)

DT   dt;            /* Input - Date to search for. */
int  *pitdd;        /* Output - index of match or insertion point if no
                       match.
                    */

     {

     /* Note - it's important that the indices be declared as signed
        ints since it's possible for itddHigh to go to -1 (if the
        item being searched for is less than the first entry in the
        table).  If it were necessary for the indices to be unsigned
        (to allow a larger table size), some coding changes would be
        necessary, but for this application ints will work fine since
        the table will not be allowed to exceed 32767 entries (in fact,
        the limit will be much lower).
     */
     register int  itddLow;
     register int  itddHigh;
     BOOL fFound;
     DD   *pddFirst;
     DT   dtTemp;
     BOOL fGreater;

     /* Lock down the tdd and get the address of the first dd in it. */
     pddFirst = TddLock ();

     /* Note - in case the tdd is empty, initialize the insertion point
        to 0 for the caller.  Also set fGreater to FALSE so if the tdd is
        empty, the 0 in itdd will get returned without being incremented.
     */
     *pitdd =  itddLow = 0;
     itddHigh = vcddUsed - 1;
     fFound = fGreater = FALSE;

     while (itddLow <= itddHigh && !fFound)
          {
          fGreater = FALSE;
          *pitdd = (itddLow + itddHigh) / 2;

          if (dt == (dtTemp = (pddFirst + *pitdd) -> dt))
               fFound = TRUE;

          else if (dt > dtTemp)
               {
               fGreater = TRUE;
               itddLow = *pitdd + 1;
               }

          else
               itddHigh = *pitdd - 1;
          }

     TddUnlock ();

     /* The search item was greater than the table item on the last
        comparison made.  Return the index of the next higher table
        entry, since this is the insertion point.  Note that if
        dt == dtTemp, the index is already that of the matching item,
        and if dt < dtTemp, the index is already that of the insertion
        point.
     */
     if (fGreater)
          (*pitdd)++;

     return (fFound);
     }
```

## Description

FSearchTdd - Search the tdd for the specified DT. If found, return TRUE and the index of the matching entry. If not found, return FALSE and the index of where to insert (the first dd having a DT greater than the one searched for).

### Parameters

| Parameter | Notes |
| --- | --- |
| `dt` | Declared as `dt`. See the source comment above. |
| `pitdd` | Declared as `pitdd`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `dt`, `pitdd`, `itdd`, `itdd`, `itdd`.
- Calls detected in the body (see Calls section): `tddlock`, `tddunlock`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| AlarmToggle | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L137) | 137 | call | confirmed |
| GetNextAlarm | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L378) | 378 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L315) | 315 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L316) | 316 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L450) | 450 | call | confirmed |
| Reconnect | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L464) | 464 | call | confirmed |
| FFlushDr | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L565) | 565 | call | confirmed |
| ProcessShellOptions | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L706) | 706 | call | confirmed |
| ProcessShellOptions | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L707) | 707 | call | confirmed |
| CmdMark | [WIN31/APPS/CALENDAR/CALMARK.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMARK.C#L43) | 43 | call | confirmed |
| GetMarkedDays | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L560) | 560 | call | confirmed |
| GetRangeOfDates | [WIN31/APPS/CALENDAR/CALREM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L96) | 96 | call | confirmed |
| GetRangeOfDates | [WIN31/APPS/CALENDAR/CALREM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L101) | 101 | call | confirmed |
| DeleteSpecial | [WIN31/APPS/CALENDAR/CALSPECL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L141) | 141 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L328) | 328 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 137
     dt = pdr -> dt;
     DrUnlockCur ();
     FSearchTdd (dt, &itdd);
     (TddLock () + itdd) -> cAlarms += fAlarm ? 1 : -1;
     TddUnlock ();
```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 378
     idrFree = IdrFree ();

     for (FSearchTdd (ftStart.dt, &itdd); itdd < vcddUsed; itdd++)
          {
          pdd = TddLock () + itdd;
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 315
	  case IDCM_MARK:
	       dt = DtFromPd3(&vd3Sel);    /* fetch selected day */
	       FSearchTdd (dt, &itdd);
	       pdd = TddLock() + itdd;
	       TddUnlock();
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 316

     /* See if this date is already in the tdd. */
     if (!FSearchTdd (dtTarget, &itdd))
          {
          /* Not found, try to insert it. */
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 450
             kicked out must be in the tdd.
          */
          FSearchTdd (dtKickOut, &itdd);

          /* Say the kicked out date is no longer in memory, and change
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 464
                  already marked the DR as free (which this one is not).
               */
               FSearchTdd (pdr -> dt, &itdd);
               (TddLock () + itdd) -> idr = idr;
               TddUnlock ();
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 565
                  of FSearchTdd.
               */
               FSearchTdd (pdr -> dt, &itdd);
               (pdd = TddLock () + itdd) -> idr = IDRNIL;

```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 706
	vdtTo = DTLAST;			// to December 31, 2099. 

    FSearchTdd (vdtFrom, &vitddFirst);	// first day in the file
    FSearchTdd (vdtTo, &vitddMax);		// last day in the file

```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 707

    FSearchTdd (vdtFrom, &vitddFirst);	// first day in the file
    FSearchTdd (vdtTo, &vitddMax);		// last day in the file

/* Bug 10922:  Bring up the dialog before printing.  10 Sept 1991  Clark Cyr */
```

```c
// File: WIN31/APPS/CALENDAR/CALMARK.C, line 43
     */
     dt = DtFromPd3 (&vd3Sel);
     FSearchTdd (dt, &itdd);

     /* Mark or unmark the DD (toggle its state). */
```

```c
// File: WIN31/APPS/CALENDAR/CALMONTH.C, line 560
        days within the current month.
     */
     FSearchTdd (dtFirst, &itdd);

     /* Lock the tdd and looking at all dates in the current month,
```

```c
// File: WIN31/APPS/CALENDAR/CALREM.C, line 96
             higher than it is returned.
          */
          FSearchTdd (vdtFrom, &vitddFirst);

          /* Get the index of the last date in the range + 1.  If an exact
```

```c
// File: WIN31/APPS/CALENDAR/CALREM.C, line 101
             match is found, increment to get the one beyond the range.
           */
          if (FSearchTdd (vdtTo, &vitddMax))
               vitddMax++;

```

```c
// File: WIN31/APPS/CALENDAR/CALSPECL.C, line 141
             Decrement the count of alarms for this date.
          */
          FSearchTdd (ftTemp.dt, &itdd);
          (TddLock () + itdd) -> cAlarms--;
          TddUnlock ();
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 328
/* From caltdd.c : */
VOID PASCAL     InitTdd (VOID);
BOOL PASCAL     FSearchTdd (DT, int *);
BOOL PASCAL     FGrowTdd (int, int);
VOID PASCAL     ShrinkTdd (int, int);
```

## Calls

- [TddLock](/functions/calendar/tddlock) — `DD * PASCAL TddLock ()`
- [TddUnlock](/functions/calendar/tddunlock) — `VOID PASCAL TddUnlock ()`

## Related

- [InitTdd](/functions/calendar/inittdd) (`WIN31/APPS/CALENDAR/CALTDD.C:34`)
- [FGrowTdd](/functions/calendar/fgrowtdd) (`WIN31/APPS/CALENDAR/CALTDD.C:122`)
- [ShrinkTdd](/functions/calendar/shrinktdd) (`WIN31/APPS/CALENDAR/CALTDD.C:172`)
- [BltByte](/functions/calendar/bltbyte) (`WIN31/APPS/CALENDAR/CALTDD.C:207`)
- [DeleteEmptyDd](/functions/calendar/deleteemptydd) (`WIN31/APPS/CALENDAR/CALTDD.C:255`)
- [TddLock](/functions/calendar/tddlock) (`WIN31/APPS/CALENDAR/CALTDD.C:274`)
- [TddUnlock](/functions/calendar/tddunlock) (`WIN31/APPS/CALENDAR/CALTDD.C:283`)
