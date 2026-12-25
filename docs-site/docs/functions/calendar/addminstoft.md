---
title: "AddMinsToFt function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALMAIN.C, lines 383–403. Defined in WIN31/APPS/CALENDAR/CALMAIN.C lines 383 to 403 in the calendar module of"
keywords: ["AddMinsToFt", "AddMinsToFt", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/addminstoft"
sidebar_label: "AddMinsToFt"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "AddMinsToFt function reference \u00b7 WIN31-docs", "name": "AddMinsToFt", "description": "Function defined in WIN31/APPS/CALENDAR/CALMAIN.C, lines 383\u2013403. Defined in WIN31/APPS/CALENDAR/CALMAIN.C lines 383 to 403 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/addminstoft", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "AddMinsToFt", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/addminstoft"}]}, {"@type": "SoftwareSourceCode", "name": "AddMinsToFt", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L383-L403"}]}`}</script>
</Head>

# `AddMinsToFt`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALMAIN.C, lines 383–403.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L383-L403) |
| Line range | 383–403 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `324520035a91c2da…` |
| Symbol ID | `AddMinsToFt-feb97f06` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L416), lines 416–416

## Signature

```c
VOID FAR PASCAL AddMinsToFt (pft, cMin) FT *pft; WORD cMin; /* Not to exceed the minutes in one day (1440). */
```

## Full definition

```c
VOID FAR PASCAL AddMinsToFt (pft, cMin)
    FT   *pft;
    WORD cMin;          /* Not to exceed the minutes in one day (1440). */
    {
    /* Add cMin to the time.  Note that the highest legitimate
       TM and the largest cMin cannot overflow a WORD, which
       is what a TM is, so we needn't worry about overflow here.
    */
    if ((pft -> tm += cMin) > TMLAST)
         {
         /* The time wrapped into the next day.  Adjust down the time,
            and increment the day.  If the date goes beyond DTLAST (that
            of December 31, 2099, the value should still be OK for the
            caller since it will only be used for comparison purposes.
            Anyway, I will be dead when that case comes up, so if it doesn't
            work correctly, it won't be my problem.
         */
         pft -> tm -= TMLAST + 1;
         pft -> dt++;
         }
    }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `pft` | Declared in the signature as `pft`. No further role is stated in the source comments. |
| `cMin` | Declared in the signature as `cMin`. No further role is stated in the source comments. |

### Returns

Returns a value of the declared type `VOID FAR PASCAL`.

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
- Global(s) declared for this file referenced by name in the body: `FAR`, `FAR`, `FAR`, `FAR`, `FAR`, `pft`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FnAckAlarms | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L295) | 295 | call | confirmed |
| AlarmCheck | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L331) | 331 | call | confirmed |
| AlarmCheck | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L375) | 375 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L416) | 416 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 295
               */
               ftTemp = vftCur;
               AddMinsToFt (&ftTemp, vcMinEarlyRing + 1);
               GetNextAlarm (&vftAlarmFirst, &ftTemp, TRUE, hwnd);

```

```c
// File: WIN31/APPS/CALENDAR/CALMAIN.C, line 331
     */
     ftTemp = vftCur;
     AddMinsToFt (&ftTemp, vcMinEarlyRing);
     if (CompareFt (&ftTemp, &vftAlarmNext) > -1)
          {
```

```c
// File: WIN31/APPS/CALENDAR/CALMAIN.C, line 375
          */
          ftTemp = vftAlarmNext;
          AddMinsToFt (&ftTemp, 1);
          GetNextAlarm (&vftAlarmNext, &ftTemp, FALSE, (HWND)NULL);
          }
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 416
VOID FAR PASCAL CalTimer (BOOL);
VOID FAR PASCAL AlarmCheck (VOID);
VOID FAR PASCAL AddMinsToFt (FT *, WORD);
int  FAR PASCAL CompareFt (FT *, FT *);

```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [WinMain](/functions/calendar/winmain) (`WIN31/APPS/CALENDAR/CALMAIN.C:20`)
- [FKeyFiltered](/functions/calendar/fkeyfiltered) (`WIN31/APPS/CALENDAR/CALMAIN.C:74`)
- [CalTimer](/functions/calendar/caltimer) (`WIN31/APPS/CALENDAR/CALMAIN.C:187`)
- [AlarmCheck](/functions/calendar/alarmcheck) (`WIN31/APPS/CALENDAR/CALMAIN.C:321`)
- [CompareFt](/functions/calendar/compareft) (`WIN31/APPS/CALENDAR/CALMAIN.C:413`)
