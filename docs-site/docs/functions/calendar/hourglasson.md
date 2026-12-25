---
title: "HourGlassOn function reference · WIN31-docs"
description: "HourGlassOn - put up the hour glass cursor and remember what the cursor was before. Defined in WIN31/APPS/CALENDAR/CALREM.C lines 220 to 230 in the calendar"
keywords: ["HourGlassOn", "HourGlassOn", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/hourglasson"
sidebar_label: "HourGlassOn"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "HourGlassOn function reference \u00b7 WIN31-docs", "name": "HourGlassOn", "description": "HourGlassOn - put up the hour glass cursor and remember what the cursor was before. Defined in WIN31/APPS/CALENDAR/CALREM.C lines 220 to 230 in the calendar", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/hourglasson", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "HourGlassOn", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/hourglasson"}]}, {"@type": "SoftwareSourceCode", "name": "HourGlassOn", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L220-L230"}]}`}</script>
</Head>

# `HourGlassOn`

HourGlassOn - put up the hour glass cursor and remember what the cursor was before.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALREM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L220-L230) |
| Line range | 220–230 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `574f4f52ce996b59…` |
| Symbol ID | `HourGlassOn-5567be98` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L288), lines 288–288

## Signature

```c
VOID PASCAL HourGlassOn ()
```

## Full definition

```c
VOID PASCAL HourGlassOn ()

     {

     register HCURSOR hcsrTemp;

     hcsrTemp = SetCursor (vhcsrWait);
     if (vcHourGlassOn++ == 0)
          vhcsrPrev = hcsrTemp;

     }
```

## Description

HourGlassOn - put up the hour glass cursor and remember what the cursor was before.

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
- Global(s) declared for this file referenced by name in the body: `vcHourGlassOn`, `vhcsrPrev`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| GetNextAlarm | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L363) | 363 | call | confirmed |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L172) | 172 | call | confirmed |
| CleanSlate | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L867) | 867 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1037) | 1037 | call | confirmed |
| BeginPrint | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L918) | 918 | call | confirmed |
| Remove | [WIN31/APPS/CALENDAR/CALREM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L128) | 128 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L288) | 288 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 363

     /* This could take some time if we hit the disk. */
     HourGlassOn();

     /* Make local copies of the FTs we were passed pointers to so we
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 172

     /* Show the hour glass cursor. */
     HourGlassOn ();

     /* Make sure we can open specified filename */
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 867

     /* Show the hour glass cursor. */
     HourGlassOn ();

     /* Take the focus away so that the current edits get recorded now
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1037

     /* Show the hour glass cursor. */
     HourGlassOn ();

     /* Start with a clean slate.  Note that if the load fails, we will
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 918

     /* Show the hour glass cursor. */
     HourGlassOn ();

     vfAbortPrint = FALSE;
```

```c
// File: WIN31/APPS/CALENDAR/CALREM.C, line 128

     /* Show the hour glass cursor. */
     HourGlassOn ();

     /* Record edits and disable focus so edits don't get recorded later
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 288
BOOL FAR PASCAL FnRemove (HWND, unsigned, WORD, LONG);
VOID PASCAL     Remove (VOID);
VOID PASCAL     HourGlassOn (VOID);
VOID PASCAL     HourGlassOff (VOID);

```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [FnRemove](/functions/calendar/fnremove) (`WIN31/APPS/CALENDAR/CALREM.C:27`)
- [GetRangeOfDates](/functions/calendar/getrangeofdates) (`WIN31/APPS/CALENDAR/CALREM.C:74`)
- [Remove](/functions/calendar/remove) (`WIN31/APPS/CALENDAR/CALREM.C:120`)
- [HourGlassOff](/functions/calendar/hourglassoff) (`WIN31/APPS/CALENDAR/CALREM.C:237`)
