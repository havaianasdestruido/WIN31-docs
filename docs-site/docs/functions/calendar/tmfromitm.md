---
title: "TmFromItm function reference · WIN31-docs"
description: "TmFromItm - map TM to an index within the range of TMs for this date. Defined in WIN31/APPS/CALENDAR/CALDAY2.C lines 133 to 144 in the calendar module of"
keywords: ["TmFromItm", "TmFromItm", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/tmfromitm"
sidebar_label: "TmFromItm"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "TmFromItm function reference \u00b7 WIN31-docs", "name": "TmFromItm", "description": "TmFromItm - map TM to an index within the range of TMs for this date. Defined in WIN31/APPS/CALENDAR/CALDAY2.C lines 133 to 144 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/tmfromitm", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "TmFromItm", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/tmfromitm"}]}, {"@type": "SoftwareSourceCode", "name": "TmFromItm", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L133-L144"}]}`}</script>
</Head>

# `TmFromItm`

TmFromItm - map TM to an index within the range of TMs for this date.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALDAY2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L133-L144) |
| Line range | 133–144 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `a07ef998fa2b9e57…` |
| Symbol ID | `TmFromItm-90663373` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L260), lines 260–260

## Signature

```c
TM PASCAL TmFromItm (itm) int itm;
```

## Full definition

```c
TM   PASCAL TmFromItm (itm)

int  itm;

     {

     TM   tm;

     MapTmAndItm (&tm, &itm);
     return (tm);

     }
```

## Description

TmFromItm - map TM to an index within the range of TMs for this date. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `itm` | Declared as `itm`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `itm`, `itm`, `tm`.
- Calls detected in the body (see Calls section): `maptmanditm`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FScrollDay | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L409) | 409 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L260) | 260 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 409
	       if (vhwndFocus == vhwnd3)
		    CalSetFocus ((HWND)NULL);
	       FillTld (TmFromItm (posNew));

/* Move the call to SetQdEc() after the call to SetDayScrollPos(), and
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 260
VOID PASCAL     AdjustDayScrollPos (int);
int  PASCAL     ItmFromTm (TM);
TM   PASCAL     TmFromItm (int);
VOID PASCAL     MapTmAndItm (TM *, int *);
TM   PASCAL     TmFromQr (QR **, QR *);
```

## Calls

- [MapTmAndItm](/functions/calendar/maptmanditm) — `VOID PASCAL MapTmAndItm (ptmMap, pitmMap) TM *ptmMap; int *pitmMap;`

## Related

- [SetDayScrollRange](/functions/calendar/setdayscrollrange) (`WIN31/APPS/CALENDAR/CALDAY2.C:26`)
- [AdjustDayScrollRange](/functions/calendar/adjustdayscrollrange) (`WIN31/APPS/CALENDAR/CALDAY2.C:53`)
- [SetDayScrollPos](/functions/calendar/setdayscrollpos) (`WIN31/APPS/CALENDAR/CALDAY2.C:70`)
- [AdjustDayScrollPos](/functions/calendar/adjustdayscrollpos) (`WIN31/APPS/CALENDAR/CALDAY2.C:91`)
- [ItmFromTm](/functions/calendar/itmfromtm) (`WIN31/APPS/CALENDAR/CALDAY2.C:116`)
- [MapTmAndItm](/functions/calendar/maptmanditm) (`WIN31/APPS/CALENDAR/CALDAY2.C:153`)
- [TmFromQr](/functions/calendar/tmfromqr) (`WIN31/APPS/CALENDAR/CALDAY2.C:222`)
- [TmNextRegular](/functions/calendar/tmnextregular) (`WIN31/APPS/CALENDAR/CALDAY2.C:253`)
