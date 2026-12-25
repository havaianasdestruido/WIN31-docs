---
title: "AdjustDayScrollPos function reference · WIN31-docs"
description: "AdjustDayScrollPos - adjust the position of the thumb relative to its old position. Defined in WIN31/APPS/CALENDAR/CALDAY2.C lines 91 to 102 in the calendar"
keywords: ["AdjustDayScrollPos", "AdjustDayScrollPos", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/adjustdayscrollpos"
sidebar_label: "AdjustDayScrollPos"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "AdjustDayScrollPos function reference \u00b7 WIN31-docs", "name": "AdjustDayScrollPos", "description": "AdjustDayScrollPos - adjust the position of the thumb relative to its old position. Defined in WIN31/APPS/CALENDAR/CALDAY2.C lines 91 to 102 in the calendar", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/adjustdayscrollpos", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "AdjustDayScrollPos", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/adjustdayscrollpos"}]}, {"@type": "SoftwareSourceCode", "name": "AdjustDayScrollPos", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L91-L102"}]}`}</script>
</Head>

# `AdjustDayScrollPos`

AdjustDayScrollPos - adjust the position of the thumb relative to its old position.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALDAY2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L91-L102) |
| Line range | 91–102 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `ec2b3efc62f629d5…` |
| Symbol ID | `AdjustDayScrollPos-858d2438` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L258), lines 258–258

## Signature

```c
VOID PASCAL AdjustDayScrollPos (ctm) int ctm; /* Positive to increase thumb position (towards bottom of window), negative to decrease thumb (towards top of window). */
```

## Full definition

```c
VOID PASCAL AdjustDayScrollPos (ctm)

int  ctm;                /* Positive to increase thumb position (towards
                            bottom of window), negative to decrease thumb
                            (towards top of window).
                         */

     {

     SetDayScrollPos (GetScrollPos (vhwnd2B, SB_VERT) + ctm);

     }
```

## Description

AdjustDayScrollPos - adjust the position of the thumb relative to its old position.

### Parameters

| Parameter | Notes |
| --- | --- |
| `ctm` | Declared as `ctm`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `ctm`.
- Calls detected in the body (see Calls section): `setdayscrollpos`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| ScrollDownDay | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L535) | 535 | call | confirmed |
| ScrollUpDay | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L654) | 654 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L258) | 258 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 535
          {
	  UpdateWindow (vhwnd2B);
	  AdjustDayScrollPos (-ctm);

	  /* Need to update edit ctl window incase obscurred by popup. */
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 654
	  InvalidateRect(vhwnd2B, (LPRECT)&rect, TRUE);
	  UpdateWindow (vhwnd2B);
	  AdjustDayScrollPos (ctm);

	  /* Need to update edit ctl window incase obscurred by popup. */
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 258
VOID PASCAL     AdjustDayScrollRange (int);
VOID PASCAL     SetDayScrollPos (int);
VOID PASCAL     AdjustDayScrollPos (int);
int  PASCAL     ItmFromTm (TM);
TM   PASCAL     TmFromItm (int);
```

## Calls

- [SetDayScrollPos](/functions/calendar/setdayscrollpos) — `VOID PASCAL SetDayScrollPos (itm) register int itm;`

## Related

- [SetDayScrollRange](/functions/calendar/setdayscrollrange) (`WIN31/APPS/CALENDAR/CALDAY2.C:26`)
- [AdjustDayScrollRange](/functions/calendar/adjustdayscrollrange) (`WIN31/APPS/CALENDAR/CALDAY2.C:53`)
- [SetDayScrollPos](/functions/calendar/setdayscrollpos) (`WIN31/APPS/CALENDAR/CALDAY2.C:70`)
- [ItmFromTm](/functions/calendar/itmfromtm) (`WIN31/APPS/CALENDAR/CALDAY2.C:116`)
- [TmFromItm](/functions/calendar/tmfromitm) (`WIN31/APPS/CALENDAR/CALDAY2.C:133`)
- [MapTmAndItm](/functions/calendar/maptmanditm) (`WIN31/APPS/CALENDAR/CALDAY2.C:153`)
- [TmFromQr](/functions/calendar/tmfromqr) (`WIN31/APPS/CALENDAR/CALDAY2.C:222`)
- [TmNextRegular](/functions/calendar/tmnextregular) (`WIN31/APPS/CALENDAR/CALDAY2.C:253`)
