---
title: "IdrFree function reference · WIN31-docs"
description: "IdrFree - find a free DR. Defined in WIN31/APPS/CALENDAR/CALALARM.C lines 464 to 488 in the calendar module of WIN31-docs."
keywords: ["IdrFree", "IdrFree", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/idrfree"
sidebar_label: "IdrFree"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "IdrFree function reference \u00b7 WIN31-docs", "name": "IdrFree", "description": "IdrFree - find a free DR. Defined in WIN31/APPS/CALENDAR/CALALARM.C lines 464 to 488 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/idrfree", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "IdrFree", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/idrfree"}]}, {"@type": "SoftwareSourceCode", "name": "IdrFree", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L464-L488"}]}`}</script>
</Head>

# `IdrFree`

IdrFree - find a free DR.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L464-L488) |
| Line range | 464–488 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `3a8f481894998415…` |
| Symbol ID | `IdrFree-5c00725c` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L373), lines 373–373

## Signature

```c
int PASCAL IdrFree ()
```

## Full definition

```c
int  PASCAL IdrFree ()

     {

     register int   idr;
     register DT    dt;

     /* Find a free DR to read the date into.  There is guaranteed
        to be at least one free one since there are 3 and we keep at
        most 2 dates in memory at one time, so finding a free one
        will terminate this loop with idr containing the index of the
        free DR.
     */
     idr = CDR;
     do
          {
          idr--;
          dt = PdrLock (idr) -> dt;
          DrUnlock (idr);
          }
     while (dt != DTNIL);

     return (idr);

     }
```

## Description

IdrFree - find a free DR. */

### Parameters

This function declares no parameters.

### Returns

Returns a value of the declared type `int`.

### Side effects

Not stated in the source comments; see the calls and globals referenced in the body (above).

### Memory ownership

Memory ownership is mentioned in the source comment; read it above.

### Thread safety

Not stated in the source comments.

### Interrupt safety

Not stated in the source comments.

### Complexity

Not stated in the source comments.

- Behaviour summary is taken from the comment block preceding the definition in the source.
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `PASCAL`, `PASCAL`, `idr`.
- Calls detected in the body (see Calls section): `pdrlock`, `drunlock`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| GetNextAlarm | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L376) | 376 | call | confirmed |
| GetNextAlarm | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L403) | 403 | address | possible |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L356) | 356 | call | confirmed |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L267) | 267 | call | confirmed |
| Print | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L244) | 244 | call | confirmed |
| Print | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L277) | 277 | address | possible |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L373) | 373 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 376

     /* Find a free DR in case we need to read in from disk. */
     idrFree = IdrFree ();

     for (FSearchTdd (ftStart.dt, &itdd); itdd < vcddUsed; itdd++)
```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 403
                  we don't need check to see if it is.
               */
               ReadTempDr (idr = idrFree, dl);
               }

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 356

     /* Find a free DR to put the target date in.  */
     idrNew = IdrFree ();

     /* In order to comply with the rule that there is always one
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 267

     /* Find a free DR to use as a buffer, and lock it.  */
     idr = IdrFree ();
     pdr = PdrLock (idr);

```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 244

     /* Find a free DR in case we need to read from the disk. */
     idrFree = IdrFree ();

     /* Say we are at the top of the page. */
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 277

	       /* Read the date from disk into the free DR. */
	       ReadTempDr (idr = idrFree, dl);
	       }

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 373
BOOL FAR PASCAL FnAckAlarms (HWND, unsigned, WORD, LONG);
VOID PASCAL far GetNextAlarm (FT *, FT *, BOOL, HWND);
int  PASCAL     IdrFree (VOID);
VOID PASCAL     ReadTempDr (int, DL);
VOID PASCAL far StartStopFlash (BOOL);
```

## Calls

- [DrUnlock](/functions/calendar/drunlock) — `VOID PASCAL DrUnlock (idr) int idr;`
- [PdrLock](/functions/calendar/pdrlock) — `DR * PASCAL PdrLock (idr) int idr;`

## Related

- [FAlarm](/functions/calendar/falarm) (`WIN31/APPS/CALENDAR/CALALARM.C:28`)
- [AlarmToggle](/functions/calendar/alarmtoggle) (`WIN31/APPS/CALENDAR/CALALARM.C:53`)
- [ProcessAlarms](/functions/calendar/processalarms) (`WIN31/APPS/CALENDAR/CALALARM.C:181`)
- [FnAckAlarms](/functions/calendar/fnackalarms) (`WIN31/APPS/CALENDAR/CALALARM.C:269`)
- [GetNextAlarm](/functions/calendar/getnextalarm) (`WIN31/APPS/CALENDAR/CALALARM.C:324`)
- [ReadTempDr](/functions/calendar/readtempdr) (`WIN31/APPS/CALENDAR/CALALARM.C:493`)
- [StartStopFlash](/functions/calendar/startstopflash) (`WIN31/APPS/CALENDAR/CALALARM.C:520`)
