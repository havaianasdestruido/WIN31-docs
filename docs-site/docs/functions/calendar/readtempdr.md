---
title: "ReadTempDr function reference · WIN31-docs"
description: "ReadTempDr - read date into DR for temporary use. Defined in WIN31/APPS/CALENDAR/CALALARM.C lines 493 to 515 in the calendar module of WIN31-docs."
keywords: ["ReadTempDr", "ReadTempDr", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/readtempdr"
sidebar_label: "ReadTempDr"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "ReadTempDr function reference \u00b7 WIN31-docs", "name": "ReadTempDr", "description": "ReadTempDr - read date into DR for temporary use. Defined in WIN31/APPS/CALENDAR/CALALARM.C lines 493 to 515 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/readtempdr", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "ReadTempDr", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/readtempdr"}]}, {"@type": "SoftwareSourceCode", "name": "ReadTempDr", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L493-L515"}]}`}</script>
</Head>

# `ReadTempDr`

ReadTempDr - read date into DR for temporary use.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L493-L515) |
| Line range | 493–515 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `72041dc330cdb1af…` |
| Symbol ID | `ReadTempDr-9e6aecff` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L374), lines 374–374

## Signature

```c
VOID PASCAL ReadTempDr (idr, dl) int idr; DL dl;
```

## Full definition

```c
VOID PASCAL ReadTempDr (idr, dl)

int  idr;
DL   dl;

     {

     register DR *pdr;

     pdr = PdrLock (idr);

     if (!FReadDrFromFile (TRUE, pdr, dl))
          {
          /* ??? Error trying to read date - what now? */
          }

     /* Make the DR still look free since we are only using it
        temporarily.
     */
     pdr -> dt = DTNIL;
     DrUnlock (idr);

     }
```

## Description

ReadTempDr - read date into DR for temporary use. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `idr` | Declared as `idr`. See the source comment above. |
| `dl` | Declared as `dl`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `PASCAL`, `PASCAL`, `idr`, `dl`.
- Calls detected in the body (see Calls section): `pdrlock`, `freaddrfromfile`, `drunlock`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| GetNextAlarm | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L403) | 403 | call | confirmed |
| Print | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L277) | 277 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L374) | 374 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 403
                  we don't need check to see if it is.
               */
               ReadTempDr (idr = idrFree, dl);
               }

```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 277

	       /* Read the date from disk into the free DR. */
	       ReadTempDr (idr = idrFree, dl);
	       }

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 374
VOID PASCAL far GetNextAlarm (FT *, FT *, BOOL, HWND);
int  PASCAL     IdrFree (VOID);
VOID PASCAL     ReadTempDr (int, DL);
VOID PASCAL far StartStopFlash (BOOL);

```

## Calls

- [DrUnlock](/functions/calendar/drunlock) — `VOID PASCAL DrUnlock (idr) int idr;`
- [FReadDrFromFile](/functions/calendar/freaddrfromfile) — `BOOL PASCAL FReadDrFromFile (fOpenClose, pdr, dl) BOOL fOpenClose; /* If TRUE, the file must be opened and then closed. If FALSE, the file is already open and should be left open. */ DL dl; /* File location of date. */ DR *pdr; /* Where to read it into. */`
- [PdrLock](/functions/calendar/pdrlock) — `DR * PASCAL PdrLock (idr) int idr;`

## Related

- [FAlarm](/functions/calendar/falarm) (`WIN31/APPS/CALENDAR/CALALARM.C:28`)
- [AlarmToggle](/functions/calendar/alarmtoggle) (`WIN31/APPS/CALENDAR/CALALARM.C:53`)
- [ProcessAlarms](/functions/calendar/processalarms) (`WIN31/APPS/CALENDAR/CALALARM.C:181`)
- [FnAckAlarms](/functions/calendar/fnackalarms) (`WIN31/APPS/CALENDAR/CALALARM.C:269`)
- [GetNextAlarm](/functions/calendar/getnextalarm) (`WIN31/APPS/CALENDAR/CALALARM.C:324`)
- [IdrFree](/functions/calendar/idrfree) (`WIN31/APPS/CALENDAR/CALALARM.C:464`)
- [StartStopFlash](/functions/calendar/startstopflash) (`WIN31/APPS/CALENDAR/CALALARM.C:520`)
