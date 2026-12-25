---
title: "StartStopFlash function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALALARM.C, lines 520–527. Defined in WIN31/APPS/CALENDAR/CALALARM.C lines 520 to 527 in the calendar module of"
keywords: ["StartStopFlash", "StartStopFlash", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/startstopflash"
sidebar_label: "StartStopFlash"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "StartStopFlash function reference \u00b7 WIN31-docs", "name": "StartStopFlash", "description": "Function defined in WIN31/APPS/CALENDAR/CALALARM.C, lines 520\u2013527. Defined in WIN31/APPS/CALENDAR/CALALARM.C lines 520 to 527 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/startstopflash", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "StartStopFlash", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/startstopflash"}]}, {"@type": "SoftwareSourceCode", "name": "StartStopFlash", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L520-L527"}]}`}</script>
</Head>

# `StartStopFlash`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALALARM.C, lines 520–527.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L520-L527) |
| Line range | 520–527 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `b5e9125fed00a596…` |
| Symbol ID | `StartStopFlash-2d0c472d` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L375), lines 375–375

## Signature

```c
VOID PASCAL far StartStopFlash (fStart) BOOL fStart; /* FALSE means stop flashing, TRUE means start flashing. */
```

## Full definition

```c
VOID PASCAL far StartStopFlash (fStart)

BOOL fStart;   /* FALSE means stop flashing, TRUE means start flashing. */

     {
     if (fStart != vfFlashing)
          FlashWindow (vhwnd0, vfFlashing = fStart);
     }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `fStart` | Declared in the signature as `fStart`. No further role is stated in the source comments. |

### Returns

Returns a value of the declared type `VOID PASCAL far`.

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `PASCAL`, `PASCAL`, `fStart`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| ProcessAlarms | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L220) | 220 | call | confirmed |
| AlarmCheck | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L360) | 360 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L375) | 375 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 220
               {
               /* Quit flashing. */
               StartStopFlash (FALSE);

               if (vfMustSyncAlarm)
```

```c
// File: WIN31/APPS/CALENDAR/CALMAIN.C, line 360

          /* Let the user know there are unacknowledged alarms. */
          StartStopFlash (TRUE);

          /* The next alarm is the first one > the one that just went off.
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 375
int  PASCAL     IdrFree (VOID);
VOID PASCAL     ReadTempDr (int, DL);
VOID PASCAL far StartStopFlash (BOOL);


```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [FAlarm](/functions/calendar/falarm) (`WIN31/APPS/CALENDAR/CALALARM.C:28`)
- [AlarmToggle](/functions/calendar/alarmtoggle) (`WIN31/APPS/CALENDAR/CALALARM.C:53`)
- [ProcessAlarms](/functions/calendar/processalarms) (`WIN31/APPS/CALENDAR/CALALARM.C:181`)
- [FnAckAlarms](/functions/calendar/fnackalarms) (`WIN31/APPS/CALENDAR/CALALARM.C:269`)
- [GetNextAlarm](/functions/calendar/getnextalarm) (`WIN31/APPS/CALENDAR/CALALARM.C:324`)
- [IdrFree](/functions/calendar/idrfree) (`WIN31/APPS/CALENDAR/CALALARM.C:464`)
- [ReadTempDr](/functions/calendar/readtempdr) (`WIN31/APPS/CALENDAR/CALALARM.C:493`)
