---
title: "TmNextRegular function reference · WIN31-docs"
description: "TmNextRegular - return the next regular TM or TMNILHIGH if there is no next regular TM. Defined in WIN31/APPS/CALENDAR/CALDAY2.C lines 253 to 270 in the"
keywords: ["TmNextRegular", "TmNextRegular", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/tmnextregular"
sidebar_label: "TmNextRegular"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "TmNextRegular function reference \u00b7 WIN31-docs", "name": "TmNextRegular", "description": "TmNextRegular - return the next regular TM or TMNILHIGH if there is no next regular TM. Defined in WIN31/APPS/CALENDAR/CALDAY2.C lines 253 to 270 in the", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/tmnextregular", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "TmNextRegular", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/tmnextregular"}]}, {"@type": "SoftwareSourceCode", "name": "TmNextRegular", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L253-L270"}]}`}</script>
</Head>

# `TmNextRegular`

TmNextRegular - return the next regular TM or TMNILHIGH if there is no next regular TM.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALDAY2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L253-L270) |
| Line range | 253–270 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `d546b6328aab592f…` |
| Symbol ID | `TmNextRegular-c1757d9b` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L263), lines 263–263

## Signature

```c
TM PASCAL TmNextRegular (tm) register TM tm;
```

## Full definition

```c
TM   PASCAL TmNextRegular (tm)

register TM tm;

     {

     register TM tmNext;

     /* Calculate the next regular appointment time. */
     tmNext = tm + vcMinInterval - (tm % vcMinInterval);

     /* Return TMNILHIGH if beyond the end of the day. */
     if (tmNext > TMLAST)
          tmNext = TMNILHIGH;

     return (tmNext);

     }
```

## Description

TmNextRegular - return the next regular TM or TMNILHIGH if there is no next regular TM.

### Parameters

| Parameter | Notes |
| --- | --- |
| `tm` | Declared as `tm`. See the source comment above. |

### Returns

Returns a value of the declared type `TM`.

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
- Global(s) declared for this file referenced by name in the body: `tm`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FGetNextLd | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L329) | 329 | call | confirmed |
| MapTmAndItm | [WIN31/APPS/CALENDAR/CALDAY2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L184) | 184 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L263) | 263 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 329
     DrUnlockCur ();

     if ((tm = min (tmFromTqr, TmNextRegular (tm))) == TMNILHIGH)
	  return (FALSE);

```

```c
// File: WIN31/APPS/CALENDAR/CALDAY2.C, line 184
     for (itm = (int)(tmCur = 0); tmCur < tmMap && itm != *pitmMap; itm++)
          {
          if ((tmCur = TmNextRegular (tmCur)) >= tmFromQr)
               {
               /* The QR TM is less than or equal to the next
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 263
VOID PASCAL     MapTmAndItm (TM *, int *);
TM   PASCAL     TmFromQr (QR **, QR *);
TM   PASCAL     TmNextRegular (TM);


```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [SetDayScrollRange](/functions/calendar/setdayscrollrange) (`WIN31/APPS/CALENDAR/CALDAY2.C:26`)
- [AdjustDayScrollRange](/functions/calendar/adjustdayscrollrange) (`WIN31/APPS/CALENDAR/CALDAY2.C:53`)
- [SetDayScrollPos](/functions/calendar/setdayscrollpos) (`WIN31/APPS/CALENDAR/CALDAY2.C:70`)
- [AdjustDayScrollPos](/functions/calendar/adjustdayscrollpos) (`WIN31/APPS/CALENDAR/CALDAY2.C:91`)
- [ItmFromTm](/functions/calendar/itmfromtm) (`WIN31/APPS/CALENDAR/CALDAY2.C:116`)
- [TmFromItm](/functions/calendar/tmfromitm) (`WIN31/APPS/CALENDAR/CALDAY2.C:133`)
- [MapTmAndItm](/functions/calendar/maptmanditm) (`WIN31/APPS/CALENDAR/CALDAY2.C:153`)
- [TmFromQr](/functions/calendar/tmfromqr) (`WIN31/APPS/CALENDAR/CALDAY2.C:222`)
