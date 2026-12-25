---
title: "ItmFromTm function reference · WIN31-docs"
description: "ItmFromTm - map a TM to an index within the range of TMs for the day. Defined in WIN31/APPS/CALENDAR/CALDAY2.C lines 116 to 128 in the calendar module of"
keywords: ["ItmFromTm", "ItmFromTm", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/itmfromtm"
sidebar_label: "ItmFromTm"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "ItmFromTm function reference \u00b7 WIN31-docs", "name": "ItmFromTm", "description": "ItmFromTm - map a TM to an index within the range of TMs for the day. Defined in WIN31/APPS/CALENDAR/CALDAY2.C lines 116 to 128 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/itmfromtm", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "ItmFromTm", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/itmfromtm"}]}, {"@type": "SoftwareSourceCode", "name": "ItmFromTm", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L116-L128"}]}`}</script>
</Head>

# `ItmFromTm`

ItmFromTm - map a TM to an index within the range of TMs for the day.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALDAY2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L116-L128) |
| Line range | 116–128 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `de7e0fec9d69ed2e…` |
| Symbol ID | `ItmFromTm-b62323a4` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L259), lines 259–259

## Signature

```c
int PASCAL ItmFromTm (tmToMap) TM tmToMap;
```

## Full definition

```c
int  PASCAL ItmFromTm (tmToMap)

TM   tmToMap;

     {

     int  itm;

     itm = -1;
     MapTmAndItm (&tmToMap, &itm);
     return (itm);

     }
```

## Description

ItmFromTm - map a TM to an index within the range of TMs for the day. If tmToMap does not exist within the day (not a regular time and not in the tqr), we return the index of the next highest TM. Therefore, to find out how many TMs there are in the day, call ItmFromTm with tmToMap == TMNILHIGH. SetDayScrollRange depends on this. Note - tmToMap must be in the closed interval 0 through TMNILHIGH.

### Parameters

| Parameter | Notes |
| --- | --- |
| `tmToMap` | Declared as `tmToMap`. See the source comment above. |

### Returns

Returns a value of the declared type `int`.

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
- Global(s) declared for this file referenced by name in the body: `itm`, `tmToMap`, `itm`.
- Calls detected in the body (see Calls section): `maptmanditm`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L404) | 404 | call | confirmed |
| SetDayScrollRange | [WIN31/APPS/CALENDAR/CALDAY2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L44) | 44 | call | confirmed |
| SetDayScrollPos | [WIN31/APPS/CALENDAR/CALDAY2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L80) | 80 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L259) | 259 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 404
            if (vfDayMode && (GetFocus() == vhwnd3))
                FScrollDay(SB_THUMBPOSITION,
                           ItmFromTm(idcm==IDCM_START ? vtmStart : tmStart12));
            break;
          }
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY2.C, line 44
        of TMs in the day.
     */
     SetScrollRange (vhwnd2B, SB_VERT, 0, ItmFromTm (TMNILHIGH) - vcln, FALSE);

     }
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY2.C, line 80
     */
     if (itm == -1)
          itm = ItmFromTm (vtld [0].tm);

     SetScrollPos (vhwnd2B, SB_VERT, itm, TRUE);
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 259
VOID PASCAL     SetDayScrollPos (int);
VOID PASCAL     AdjustDayScrollPos (int);
int  PASCAL     ItmFromTm (TM);
TM   PASCAL     TmFromItm (int);
VOID PASCAL     MapTmAndItm (TM *, int *);
```

## Calls

- [MapTmAndItm](/functions/calendar/maptmanditm) — `VOID PASCAL MapTmAndItm (ptmMap, pitmMap) TM *ptmMap; int *pitmMap;`

## Related

- [SetDayScrollRange](/functions/calendar/setdayscrollrange) (`WIN31/APPS/CALENDAR/CALDAY2.C:26`)
- [AdjustDayScrollRange](/functions/calendar/adjustdayscrollrange) (`WIN31/APPS/CALENDAR/CALDAY2.C:53`)
- [SetDayScrollPos](/functions/calendar/setdayscrollpos) (`WIN31/APPS/CALENDAR/CALDAY2.C:70`)
- [AdjustDayScrollPos](/functions/calendar/adjustdayscrollpos) (`WIN31/APPS/CALENDAR/CALDAY2.C:91`)
- [TmFromItm](/functions/calendar/tmfromitm) (`WIN31/APPS/CALENDAR/CALDAY2.C:133`)
- [MapTmAndItm](/functions/calendar/maptmanditm) (`WIN31/APPS/CALENDAR/CALDAY2.C:153`)
- [TmFromQr](/functions/calendar/tmfromqr) (`WIN31/APPS/CALENDAR/CALDAY2.C:222`)
- [TmNextRegular](/functions/calendar/tmnextregular) (`WIN31/APPS/CALENDAR/CALDAY2.C:253`)
