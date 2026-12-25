---
title: "TddLock function reference · WIN31-docs"
description: "TddLock */ Defined in WIN31/APPS/CALENDAR/CALTDD.C lines 274 to 278 in the calendar module of WIN31-docs. Signature DD * PASCAL TddLock ()."
keywords: ["TddLock", "TddLock", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/tddlock"
sidebar_label: "TddLock"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "TddLock function reference \u00b7 WIN31-docs", "name": "TddLock", "description": "TddLock */ Defined in WIN31/APPS/CALENDAR/CALTDD.C lines 274 to 278 in the calendar module of WIN31-docs. Signature DD * PASCAL TddLock ().", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/tddlock", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "TddLock", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/tddlock"}]}, {"@type": "SoftwareSourceCode", "name": "TddLock", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L274-L278"}]}`}</script>
</Head>

# `TddLock`

TddLock */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALTDD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L274-L278) |
| Line range | 274–278 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `7666d947d86f4ac7…` |
| Symbol ID | `TddLock-b37308ed` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L333), lines 333–333

## Signature

```c
DD * PASCAL TddLock ()
```

## Full definition

```c
DD   * PASCAL TddLock ()

     {
     return ((DD *)LocalLock (vhlmTdd));
     }
```

## Description

TddLock */

### Parameters

This function declares no parameters.

### Returns

Returns a value of the declared type `DD * PASCAL`.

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
| AlarmToggle | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L138) | 138 | call | confirmed |
| GetNextAlarm | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L380) | 380 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L316) | 316 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L331) | 331 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L343) | 343 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L437) | 437 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L455) | 455 | call | confirmed |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L241) | 241 | call | confirmed |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L256) | 256 | call | confirmed |
| Reconnect | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L465) | 465 | call | confirmed |
| FFlushDr | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L566) | 566 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1134) | 1134 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1146) | 1146 | call | confirmed |
| CmdMark | [WIN31/APPS/CALENDAR/CALMARK.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMARK.C#L46) | 46 | call | confirmed |
| GetMarkedDays | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L566) | 566 | call | confirmed |
| Print | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L258) | 258 | call | confirmed |
| DeleteSpecial | [WIN31/APPS/CALENDAR/CALSPECL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L142) | 142 | call | confirmed |
| FSearchTdd | [WIN31/APPS/CALENDAR/CALTDD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L74) | 74 | call | confirmed |
| FGrowTdd | [WIN31/APPS/CALENDAR/CALTDD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L160) | 160 | call | confirmed |
| ShrinkTdd | [WIN31/APPS/CALENDAR/CALTDD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L183) | 183 | call | confirmed |
| DeleteEmptyDd | [WIN31/APPS/CALENDAR/CALTDD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L264) | 264 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L333) | 333 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 138
     DrUnlockCur ();
     FSearchTdd (dt, &itdd);
     (TddLock () + itdd) -> cAlarms += fAlarm ? 1 : -1;
     TddUnlock ();

```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 380
     for (FSearchTdd (ftStart.dt, &itdd); itdd < vcddUsed; itdd++)
          {
          pdd = TddLock () + itdd;
          ftTemp.dt = pdd -> dt;
          cAlarms = pdd -> cAlarms;
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 316
	       dt = DtFromPd3(&vd3Sel);    /* fetch selected day */
	       FSearchTdd (dt, &itdd);
	       pdd = TddLock() + itdd;
	       TddUnlock();

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 331
             it has no alarms, it's not on disk, and it's not in memory.
          */
          pdd = TddLock () + itdd;
          pdd -> dt = dtTarget;
          pdd -> fMarked = FALSE;
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 343
        within the tdd.  See if the target date is already in memory.
     */
     dlTarget = (pdd = TddLock () + itdd) -> dl;
     idrTarget = pdd -> idr;
     TddUnlock ();
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 437
     pdr -> fDirty = FALSE;
     DrUnlock (idrNew);
     (TddLock () + itdd) -> idr = idrNew;
     TddUnlock ();

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 455
             the DL if the date's location has changed.
          */
          (pdd = TddLock () + itdd) -> idr = IDRNIL;
          if (dlKickOut != DLNOCHANGE)
               pdd -> dl = dlKickOut;
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 241
        the new file.
      */
     for (pddMax = (pddCur = TddLock ()) + vcddUsed; pddCur < pddMax; pddCur++)
          pddCur -> dlSave = DLNOCHANGE;

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 256
        must do this prior to bailing out if FFlushDr failed.
      */
     pddMax = (pddFirst = TddLock ()) + vcddUsed;


```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 465
               */
               FSearchTdd (pdr -> dt, &itdd);
               (TddLock () + itdd) -> idr = idr;
               TddUnlock ();

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 566
               */
               FSearchTdd (pdr -> dt, &itdd);
               (pdd = TddLock () + itdd) -> idr = IDRNIL;

               if (pdr -> cbNotes + pdr -> cbTqr == 0)
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1134
     */
     cb = cdd * sizeof (DD);
     fOk = _lread (FileHandle, (LPSTR)TddLock (), cb) == cb;
     TddUnlock ();
     FCloseFile (IDFILEORIGINAL);
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1146
        {
        fLoadToday = FALSE;
        pdd = TddLock();

        if (!FGetDateDr(pdd->dt))
```

```c
// File: WIN31/APPS/CALENDAR/CALMARK.C, line 46

     /* Mark or unmark the DD (toggle its state). */
     pdd = TddLock () + itdd;

     /* Update the month array by toggling the marked bit for the current
```

```c
// File: WIN31/APPS/CALENDAR/CALMONTH.C, line 566
        tdd.
     */
     for (pdd = TddLock () + itdd;
      itdd < vcddUsed && (dtCur = pdd -> dt) < dtMax; pdd++, itdd++)
       /* set marked bits on each day */
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 258
     for (itdd = vitddFirst; !vfAbortPrint && itdd < vitddMax; itdd++)
	  {
	  pdd = TddLock () + itdd;
	  dt = pdd -> dt;
	  dl = pdd -> dl;
```

```c
// File: WIN31/APPS/CALENDAR/CALSPECL.C, line 142
          */
          FSearchTdd (ftTemp.dt, &itdd);
          (TddLock () + itdd) -> cAlarms--;
          TddUnlock ();

```

```c
// File: WIN31/APPS/CALENDAR/CALTDD.C, line 74

     /* Lock down the tdd and get the address of the first dd in it. */
     pddFirst = TddLock ();

     /* Note - in case the tdd is empty, initialize the insertion point
```

```c
// File: WIN31/APPS/CALENDAR/CALTDD.C, line 160

     /* Block transfer up all DD at or beyond the insertion point. */
     pdd = TddLock () + itdd;
     BltByte ((BYTE *)pdd, (BYTE *)(pdd + cdd),
      (WORD)(sizeof (DD) * (vcddUsed - itdd)));
```

```c
// File: WIN31/APPS/CALENDAR/CALTDD.C, line 183

     /* Lock the tdd, and get a pointer to the deletion point. */
     pdd = TddLock () + itdd;

     /* Block transfer down all dd beyond the deletion point. */
```

<details>
<summary>Additional use sites</summary>

```c
// File: WIN31/APPS/CALENDAR/CALTDD.C, line 264
     register BOOL fEmpty;

     pdd = TddLock () + itdd;
     fEmpty = !pdd -> fMarked && pdd -> dl == DLNIL && pdd -> idr == IDRNIL;
     TddUnlock ();
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 333
BYTE * PASCAL   BltByte (BYTE *, BYTE *, WORD);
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
- [TddUnlock](/functions/calendar/tddunlock) (`WIN31/APPS/CALENDAR/CALTDD.C:283`)
