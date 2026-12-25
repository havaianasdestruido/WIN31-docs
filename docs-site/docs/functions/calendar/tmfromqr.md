---
title: "TmFromQr function reference · WIN31-docs"
description: "TmFromQr - return TM of the current QR or TMNILHIGH if there isn't one. Defined in WIN31/APPS/CALENDAR/CALDAY2.C lines 222 to 246 in the calendar module of"
keywords: ["TmFromQr", "TmFromQr", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/tmfromqr"
sidebar_label: "TmFromQr"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "TmFromQr function reference \u00b7 WIN31-docs", "name": "TmFromQr", "description": "TmFromQr - return TM of the current QR or TMNILHIGH if there isn't one. Defined in WIN31/APPS/CALENDAR/CALDAY2.C lines 222 to 246 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/tmfromqr", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "TmFromQr", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/tmfromqr"}]}, {"@type": "SoftwareSourceCode", "name": "TmFromQr", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L222-L246"}]}`}</script>
</Head>

# `TmFromQr`

TmFromQr - return TM of the current QR or TMNILHIGH if there isn't one.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALDAY2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L222-L246) |
| Line range | 222–246 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `30ed041fbd276bec…` |
| Symbol ID | `TmFromQr-feda76b9` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L262), lines 262–262

## Signature

```c
TM PASCAL TmFromQr (ppqrCur, pqrMax) QR **ppqrCur; /* Input - pqrCur points to the current QR. Output - pqrCur points to the next QR or is equal to pqrMax if no next QR. */ QR *pqrMax;
```

## Full definition

```c
TM   PASCAL TmFromQr (ppqrCur, pqrMax)

QR   **ppqrCur;          /* Input - pqrCur points to the current QR.
                            Output - pqrCur points to the next QR or
                            is equal to pqrMax if no next QR.
                         */
QR   *pqrMax;

     {

     register QR *pqr;
     register TM tm;

     /* Assume there are no more QRs. */
     tm = TMNILHIGH;

     if ((pqr = *ppqrCur) < pqrMax)
          {
          tm = pqr -> tm;
          *ppqrCur = (QR *)((BYTE *)pqr + pqr -> cb);
          }

     return (tm);

     }
```

## Description

TmFromQr - return TM of the current QR or TMNILHIGH if there isn't one. Also update pqrCur to point past the last QR we inspect. Note - Guaranteed to do the right thing if called with pqrCur == pqrMax. In this case we return TMNILHIGH and pqrCur is unchanged.

### Parameters

| Parameter | Notes |
| --- | --- |
| `ppqrCur` | Declared as `ppqrCur`. See the source comment above. |
| `pqrMax` | Declared as `pqrMax`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `ppqrCur`, `pqrMax`, `tm`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| MapTmAndItm | [WIN31/APPS/CALENDAR/CALDAY2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L177) | 177 | call | confirmed |
| MapTmAndItm | [WIN31/APPS/CALENDAR/CALDAY2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L184) | 184 | address | possible |
| MapTmAndItm | [WIN31/APPS/CALENDAR/CALDAY2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L198) | 198 | call | confirmed |
| MapTmAndItm | [WIN31/APPS/CALENDAR/CALDAY2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L199) | 199 | address | possible |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L262) | 262 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALDAY2.C, line 177

     /* Find the first QR time. */
     tmFromQr = TmFromQr (&pqrCur, pqrMax);

     /* Starting at the first possible TM of the day (0), keep going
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
// File: WIN31/APPS/CALENDAR/CALDAY2.C, line 198
                  with pqrCur == pqrMax works OK too, so no problem there.
               */
               if ((tmFromQr = TmFromQr (&pqrCur, pqrMax)) < tmCur)
                    tmCur = tmFromQr;
               }
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY2.C, line 199
               */
               if ((tmFromQr = TmFromQr (&pqrCur, pqrMax)) < tmCur)
                    tmCur = tmFromQr;
               }
          }
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 262
TM   PASCAL     TmFromItm (int);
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
- [TmNextRegular](/functions/calendar/tmnextregular) (`WIN31/APPS/CALENDAR/CALDAY2.C:253`)
