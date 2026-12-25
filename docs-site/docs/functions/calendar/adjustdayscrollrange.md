---
title: "AdjustDayScrollRange function reference · WIN31-docs"
description: "AdjustDayScrollRange - adjust the scroll bar range by the specified number of TMs. Defined in WIN31/APPS/CALENDAR/CALDAY2.C lines 53 to 65 in the calendar"
keywords: ["AdjustDayScrollRange", "AdjustDayScrollRange", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/adjustdayscrollrange"
sidebar_label: "AdjustDayScrollRange"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "AdjustDayScrollRange function reference \u00b7 WIN31-docs", "name": "AdjustDayScrollRange", "description": "AdjustDayScrollRange - adjust the scroll bar range by the specified number of TMs. Defined in WIN31/APPS/CALENDAR/CALDAY2.C lines 53 to 65 in the calendar", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/adjustdayscrollrange", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "AdjustDayScrollRange", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/adjustdayscrollrange"}]}, {"@type": "SoftwareSourceCode", "name": "AdjustDayScrollRange", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L53-L65"}]}`}</script>
</Head>

# `AdjustDayScrollRange`

AdjustDayScrollRange - adjust the scroll bar range by the specified number of TMs.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALDAY2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L53-L65) |
| Line range | 53–65 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `4dc60c34126228d7…` |
| Symbol ID | `AdjustDayScrollRange-597705cf` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L256), lines 256–256

## Signature

```c
VOID PASCAL AdjustDayScrollRange (ctm) int ctm; /* Can be negative or positive. */
```

## Full definition

```c
VOID PASCAL AdjustDayScrollRange (ctm)

int  ctm;           /* Can be negative or positive. */

     {

     int  itmMin;
     int  itmMax;

     GetScrollRange (vhwnd2B, SB_VERT, (LPINT)&itmMin, (LPINT)&itmMax);
     SetScrollRange (vhwnd2B, SB_VERT, 0, itmMax + ctm, FALSE);

     }
```

## Description

AdjustDayScrollRange - adjust the scroll bar range by the specified number of TMs.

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

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| InsertSpecial | [WIN31/APPS/CALENDAR/CALSPECL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L97) | 97 | call | confirmed |
| DeleteSpecial | [WIN31/APPS/CALENDAR/CALSPECL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L162) | 162 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L256) | 256 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALSPECL.C, line 97
          {
          /* Adjust up the scroll bar range. */
          AdjustDayScrollRange (1);

          /* Fix up the display. */
```

```c
// File: WIN31/APPS/CALENDAR/CALSPECL.C, line 162

     /* Adjust down the range of the scroll bar. */
     AdjustDayScrollRange (-1);

     /* Fix up the display. */
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 256
/* From calday2.c : */
VOID PASCAL     SetDayScrollRange (VOID);
VOID PASCAL     AdjustDayScrollRange (int);
VOID PASCAL     SetDayScrollPos (int);
VOID PASCAL     AdjustDayScrollPos (int);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [SetDayScrollRange](/functions/calendar/setdayscrollrange) (`WIN31/APPS/CALENDAR/CALDAY2.C:26`)
- [SetDayScrollPos](/functions/calendar/setdayscrollpos) (`WIN31/APPS/CALENDAR/CALDAY2.C:70`)
- [AdjustDayScrollPos](/functions/calendar/adjustdayscrollpos) (`WIN31/APPS/CALENDAR/CALDAY2.C:91`)
- [ItmFromTm](/functions/calendar/itmfromtm) (`WIN31/APPS/CALENDAR/CALDAY2.C:116`)
- [TmFromItm](/functions/calendar/tmfromitm) (`WIN31/APPS/CALENDAR/CALDAY2.C:133`)
- [MapTmAndItm](/functions/calendar/maptmanditm) (`WIN31/APPS/CALENDAR/CALDAY2.C:153`)
- [TmFromQr](/functions/calendar/tmfromqr) (`WIN31/APPS/CALENDAR/CALDAY2.C:222`)
- [TmNextRegular](/functions/calendar/tmnextregular) (`WIN31/APPS/CALENDAR/CALDAY2.C:253`)
