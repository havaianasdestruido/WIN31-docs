---
title: "SetDayScrollRange function reference · WIN31-docs"
description: "SetDayScrollRange */ Defined in WIN31/APPS/CALENDAR/CALDAY2.C lines 26 to 46 in the calendar module of WIN31-docs. Signature VOID PASCAL SetDayScrollRange ()."
keywords: ["SetDayScrollRange", "SetDayScrollRange", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/setdayscrollrange"
sidebar_label: "SetDayScrollRange"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "SetDayScrollRange function reference \u00b7 WIN31-docs", "name": "SetDayScrollRange", "description": "SetDayScrollRange */ Defined in WIN31/APPS/CALENDAR/CALDAY2.C lines 26 to 46 in the calendar module of WIN31-docs. Signature VOID PASCAL SetDayScrollRange ().", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/setdayscrollrange", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "SetDayScrollRange", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/setdayscrollrange"}]}, {"@type": "SoftwareSourceCode", "name": "SetDayScrollRange", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L26-L46"}]}`}</script>
</Head>

# `SetDayScrollRange`

SetDayScrollRange */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALDAY2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L26-L46) |
| Line range | 26–46 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `ed082ff474059fd1…` |
| Symbol ID | `SetDayScrollRange-5aff7617` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L255), lines 255–255

## Signature

```c
VOID PASCAL SetDayScrollRange ()
```

## Full definition

```c
VOID PASCAL SetDayScrollRange ()

     {

     /* Set the range so that the minimum thumb position corresponds to
        having the first TM of the day at the top of the window and
        the maximum thumb position corresponds to having the last TM
        of the day at the bottom of the window.  We want to always be
        able to work from the first TM in the window, so we observe
        that the last TM of the day is at the bottom of the window
        when the last windowful (or page) of TMs is up, and this
        is when the (ctmDay - vcln)th TM is at the top of the window.
        For example, if there are 100 TMs (0 - 99), and we can display
        10 TMs in the window (vcln == 10), we are maxed out when
        90 through 99 are in the window.
        Note that calling ItmFromTm with TMNILHIGH returns the count
        of TMs in the day.
     */
     SetScrollRange (vhwnd2B, SB_VERT, 0, ItmFromTm (TMNILHIGH) - vcln, FALSE);

     }
```

## Description

SetDayScrollRange */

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
- Calls detected in the body (see Calls section): `itmfromtm`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FCalSize | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L109) | 109 | call | confirmed |
| SwitchToDate | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L124) | 124 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L255) | 255 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 109
                    if (vfDayMode)
                        {
			SetDayScrollRange();

			/* If our resizing made window bigger, pick up extra
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 124
	time the day is changed.)
     */
     SetDayScrollRange ();
     SetDayScrollPos (-1);

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 255

/* From calday2.c : */
VOID PASCAL     SetDayScrollRange (VOID);
VOID PASCAL     AdjustDayScrollRange (int);
VOID PASCAL     SetDayScrollPos (int);
```

## Calls

- [ItmFromTm](/functions/calendar/itmfromtm) — `int PASCAL ItmFromTm (tmToMap) TM tmToMap;`

## Related

- [AdjustDayScrollRange](/functions/calendar/adjustdayscrollrange) (`WIN31/APPS/CALENDAR/CALDAY2.C:53`)
- [SetDayScrollPos](/functions/calendar/setdayscrollpos) (`WIN31/APPS/CALENDAR/CALDAY2.C:70`)
- [AdjustDayScrollPos](/functions/calendar/adjustdayscrollpos) (`WIN31/APPS/CALENDAR/CALDAY2.C:91`)
- [ItmFromTm](/functions/calendar/itmfromtm) (`WIN31/APPS/CALENDAR/CALDAY2.C:116`)
- [TmFromItm](/functions/calendar/tmfromitm) (`WIN31/APPS/CALENDAR/CALDAY2.C:133`)
- [MapTmAndItm](/functions/calendar/maptmanditm) (`WIN31/APPS/CALENDAR/CALDAY2.C:153`)
- [TmFromQr](/functions/calendar/tmfromqr) (`WIN31/APPS/CALENDAR/CALDAY2.C:222`)
- [TmNextRegular](/functions/calendar/tmnextregular) (`WIN31/APPS/CALENDAR/CALDAY2.C:253`)
