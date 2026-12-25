---
title: "TddUnlock function reference · WIN31-docs"
description: "TddUnlock */ Defined in WIN31/APPS/CALENDAR/CALTDD.C lines 283 to 287 in the calendar module of WIN31-docs. Signature VOID PASCAL TddUnlock ()."
keywords: ["TddUnlock", "TddUnlock", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/tddunlock"
sidebar_label: "TddUnlock"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "TddUnlock function reference \u00b7 WIN31-docs", "name": "TddUnlock", "description": "TddUnlock */ Defined in WIN31/APPS/CALENDAR/CALTDD.C lines 283 to 287 in the calendar module of WIN31-docs. Signature VOID PASCAL TddUnlock ().", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/tddunlock", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "TddUnlock", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/tddunlock"}]}, {"@type": "SoftwareSourceCode", "name": "TddUnlock", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L283-L287"}]}`}</script>
</Head>

# `TddUnlock`

TddUnlock */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALTDD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L283-L287) |
| Line range | 283–287 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `334f14896686aca2…` |
| Symbol ID | `TddUnlock-5e446723` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L334), lines 334–334

## Signature

```c
VOID PASCAL TddUnlock ()
```

## Full definition

```c
VOID PASCAL TddUnlock ()

     {
     LocalUnlock (vhlmTdd);
     }
```

## Description

TddUnlock */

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

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| AlarmToggle | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L139) | 139 | call | confirmed |
| GetNextAlarm | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L385) | 385 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L317) | 317 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L337) | 337 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L345) | 345 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L438) | 438 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L458) | 458 | call | confirmed |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L244) | 244 | call | confirmed |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L290) | 290 | call | confirmed |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L403) | 403 | call | confirmed |
| Reconnect | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L466) | 466 | call | confirmed |
| FFlushDr | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L613) | 613 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1135) | 1135 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1150) | 1150 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1155) | 1155 | call | confirmed |
| CmdMark | [WIN31/APPS/CALENDAR/CALMARK.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMARK.C#L58) | 58 | call | confirmed |
| GetMarkedDays | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L572) | 572 | call | confirmed |
| Print | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L262) | 262 | call | confirmed |
| DeleteSpecial | [WIN31/APPS/CALENDAR/CALSPECL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L143) | 143 | call | confirmed |
| FSearchTdd | [WIN31/APPS/CALENDAR/CALTDD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L102) | 102 | call | confirmed |
| FGrowTdd | [WIN31/APPS/CALENDAR/CALTDD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L163) | 163 | call | confirmed |
| ShrinkTdd | [WIN31/APPS/CALENDAR/CALTDD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L192) | 192 | call | confirmed |
| DeleteEmptyDd | [WIN31/APPS/CALENDAR/CALTDD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L266) | 266 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L334) | 334 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 139
     FSearchTdd (dt, &itdd);
     (TddLock () + itdd) -> cAlarms += fAlarm ? 1 : -1;
     TddUnlock ();

     ftTemp.dt = dt;
```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 385
          dl = pdd -> dl;
          idr = pdd -> idr;
          TddUnlock ();

          if (cAlarms == 0)
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 317
	       FSearchTdd (dt, &itdd);
	       pdd = TddLock() + itdd;
	       TddUnlock();

	       viMarkSymbol = pdd->fMarked;   /* set viMarkSymbol with active
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 337
          pdd -> dl = DLNIL;
          pdd -> idr = IDRNIL;
          TddUnlock ();
          }

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 345
     dlTarget = (pdd = TddLock () + itdd) -> dl;
     idrTarget = pdd -> idr;
     TddUnlock ();
     if (idrTarget != IDRNIL)
          {
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 438
     DrUnlock (idrNew);
     (TddLock () + itdd) -> idr = idrNew;
     TddUnlock ();

     if (dtKickOut != DTNIL)
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 458
          if (dlKickOut != DLNOCHANGE)
               pdd -> dl = dlKickOut;
          TddUnlock ();

          /* Get rid of the DD of the kicked out date if it's "empty". */
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 244
          pddCur -> dlSave = DLNOCHANGE;

     TddUnlock ();


```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 290

     /* Finished with the tdd - unlock it. */
     TddUnlock ();

     /* Reconnect the DRs with their DDs. */
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 403

     /* Unlock the tdd. */
     TddUnlock ();

     /* Try to delete the new file.  If an error occurs, ignore it.
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 466
               FSearchTdd (pdr -> dt, &itdd);
               (TddLock () + itdd) -> idr = idr;
               TddUnlock ();

               /* If the Save succeeded then the DR is now clean.  If
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 613

               /* Unlock the tdd. */
               TddUnlock ();
               }

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1135
     cb = cdd * sizeof (DD);
     fOk = _lread (FileHandle, (LPSTR)TddLock (), cb) == cb;
     TddUnlock ();
     FCloseFile (IDFILEORIGINAL);

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1150
        if (!FGetDateDr(pdd->dt))
            {
            TddUnlock();
            goto error2;
            }
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1155

        GetD3FromDt(pdd->dt, &d3First);
        TddUnlock();
        }

```

```c
// File: WIN31/APPS/CALENDAR/CALMARK.C, line 58
     pdd -> fMarked = viMarkSymbol;

     TddUnlock();
     /* If in month mode, cause the marking box to be drawn or erased. */
     if (!vfDayMode)
```

```c
// File: WIN31/APPS/CALENDAR/CALMONTH.C, line 572
	      vrgbMonth [vwWeekdayFirst + (dtCur - dtFirst)] |= pdd -> fMarked;

     TddUnlock ();
     }

```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 262
	  dl = pdd -> dl;
	  idr = pdd -> idr;
	  TddUnlock ();

	  if (idr == IDRNIL)
```

```c
// File: WIN31/APPS/CALENDAR/CALSPECL.C, line 143
          FSearchTdd (ftTemp.dt, &itdd);
          (TddLock () + itdd) -> cAlarms--;
          TddUnlock ();

          ftTemp.tm = vtmSpecial;
```

```c
// File: WIN31/APPS/CALENDAR/CALTDD.C, line 102
          }

     TddUnlock ();

     /* The search item was greater than the table item on the last
```

<details>
<summary>Additional use sites</summary>

```c
// File: WIN31/APPS/CALENDAR/CALTDD.C, line 163
     BltByte ((BYTE *)pdd, (BYTE *)(pdd + cdd),
      (WORD)(sizeof (DD) * (vcddUsed - itdd)));
     TddUnlock ();

     vcddUsed = cddUsedNew;
```

```c
// File: WIN31/APPS/CALENDAR/CALTDD.C, line 192
     vcddUsed -= cdd;

     TddUnlock ();

     if (vcddAllocated > (cddAllocatedNew = vcddUsed + CDDEXTRA))
```

```c
// File: WIN31/APPS/CALENDAR/CALTDD.C, line 266
     pdd = TddLock () + itdd;
     fEmpty = !pdd -> fMarked && pdd -> dl == DLNIL && pdd -> idr == IDRNIL;
     TddUnlock ();
     if (fEmpty)
          ShrinkTdd (itdd, 1);
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 334
VOID PASCAL     DeleteEmptyDd (int);
DD   * PASCAL   TddLock (VOID);
VOID PASCAL     TddUnlock (VOID);


```

</details>

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [InitTdd](/functions/calendar/inittdd) (`WIN31/APPS/CALENDAR/CALTDD.C:34`)
- [FSearchTdd](/functions/calendar/fsearchtdd) (`WIN31/APPS/CALENDAR/CALTDD.C:48`)
- [FGrowTdd](/functions/calendar/fgrowtdd) (`WIN31/APPS/CALENDAR/CALTDD.C:122`)
- [ShrinkTdd](/functions/calendar/shrinktdd) (`WIN31/APPS/CALENDAR/CALTDD.C:172`)
- [BltByte](/functions/calendar/bltbyte) (`WIN31/APPS/CALENDAR/CALTDD.C:207`)
- [DeleteEmptyDd](/functions/calendar/deleteemptydd) (`WIN31/APPS/CALENDAR/CALTDD.C:255`)
- [TddLock](/functions/calendar/tddlock) (`WIN31/APPS/CALENDAR/CALTDD.C:274`)
