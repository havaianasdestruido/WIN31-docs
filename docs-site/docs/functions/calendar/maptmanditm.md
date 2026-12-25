---
title: "MapTmAndItm function reference · WIN31-docs"
description: "MapTmAndItm - map TM to itm and vice versa. Defined in WIN31/APPS/CALENDAR/CALDAY2.C lines 153 to 211 in the calendar module of WIN31-docs."
keywords: ["MapTmAndItm", "MapTmAndItm", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/maptmanditm"
sidebar_label: "MapTmAndItm"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "MapTmAndItm function reference \u00b7 WIN31-docs", "name": "MapTmAndItm", "description": "MapTmAndItm - map TM to itm and vice versa. Defined in WIN31/APPS/CALENDAR/CALDAY2.C lines 153 to 211 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/maptmanditm", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "MapTmAndItm", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/maptmanditm"}]}, {"@type": "SoftwareSourceCode", "name": "MapTmAndItm", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L153-L211"}]}`}</script>
</Head>

# `MapTmAndItm`

MapTmAndItm - map TM to itm and vice versa.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALDAY2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L153-L211) |
| Line range | 153–211 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `6623675ee7eb1aa5…` |
| Symbol ID | `MapTmAndItm-4b1fc555` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L261), lines 261–261

## Signature

```c
VOID PASCAL MapTmAndItm (ptmMap, pitmMap) TM *ptmMap; int *pitmMap;
```

## Full definition

```c
VOID PASCAL MapTmAndItm (ptmMap, pitmMap)

TM   *ptmMap;
int  *pitmMap;

     {

     register TM tmCur;
     register TM tmFromQr;
     TM   tmMap;
     DR   *pdr;
     QR   *pqrCur;
     QR   *pqrMax;
     int  itm;
     BOOL fMapTmToItm;

     tmMap = (fMapTmToItm = *pitmMap == -1) ? *ptmMap : TMNILHIGH;

     /* Lock the DR, and get First and Max pointers for the tqr. */
     pdr = PdrLockCur ();
     pqrMax = (QR *)((BYTE *)(pqrCur = (QR *)PbTqrFromPdr (pdr))
      + pdr -> cbTqr);

     /* Find the first QR time. */
     tmFromQr = TmFromQr (&pqrCur, pqrMax);

     /* Starting at the first possible TM of the day (0), keep going
        until we find a TM greater than or equal to the one we're mapping.
     */
     for (itm = (int)(tmCur = 0); tmCur < tmMap && itm != *pitmMap; itm++)
          {
          if ((tmCur = TmNextRegular (tmCur)) >= tmFromQr)
               {
               /* The QR TM is less than or equal to the next
                  regular TM, so use the one from the QR in order to
                  skip over it.

                  Note - At this point, both tmCur and tmFromQr could
                  be TMNILHIGH (because there aren't anymore QRs
                  and there are no more regular times.  This works OK
                  since we end up using TMNILHIGH which will terminate
                  terminate the loop since TMNILHIGH is the highest value
                  the caller is permitted to pass.  Calling TmFromQr
                  with pqrCur == pqrMax works OK too, so no problem there.
               */
               if ((tmFromQr = TmFromQr (&pqrCur, pqrMax)) < tmCur)
                    tmCur = tmFromQr;
               }
          }

     DrUnlockCur ();

     /* Pass back the mapped value to the caller. */
     if (fMapTmToItm)
          *pitmMap = itm;
     else
          *ptmMap = tmCur;

     }
```

## Description

MapTmAndItm - map TM to itm and vice versa. To map a TM to an itm: *ptmMap == TM to map, *pitmMap == -1. To map an itm to a TM:: *ptmMap == don't care, *pitmMap == itm to map.

### Parameters

| Parameter | Notes |
| --- | --- |
| `ptmMap` | Declared as `ptmMap`. See the source comment above. |
| `pitmMap` | Declared as `pitmMap`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `itm`, `itm`, `ptmMap`, `pitmMap`, `pqrMax`.
- Calls detected in the body (see Calls section): `pdrlockcur`, `pbtqrfrompdr`, `tmfromqr`, `tmnextregular`, `drunlockcur`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| ItmFromTm | [WIN31/APPS/CALENDAR/CALDAY2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L125) | 125 | call | confirmed |
| TmFromItm | [WIN31/APPS/CALENDAR/CALDAY2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L141) | 141 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L261) | 261 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALDAY2.C, line 125

     itm = -1;
     MapTmAndItm (&tmToMap, &itm);
     return (itm);

```

```c
// File: WIN31/APPS/CALENDAR/CALDAY2.C, line 141
     TM   tm;

     MapTmAndItm (&tm, &itm);
     return (tm);

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 261
int  PASCAL     ItmFromTm (TM);
TM   PASCAL     TmFromItm (int);
VOID PASCAL     MapTmAndItm (TM *, int *);
TM   PASCAL     TmFromQr (QR **, QR *);
TM   PASCAL     TmNextRegular (TM);
```

## Calls

- [DrUnlockCur](/functions/calendar/drunlockcur) — `VOID PASCAL DrUnlockCur ()`
- [PbTqrFromPdr](/functions/calendar/pbtqrfrompdr) — `BYTE * PASCAL PbTqrFromPdr (pdr) DR *pdr;`
- [PdrLockCur](/functions/calendar/pdrlockcur) — `DR * PASCAL PdrLockCur ()`
- [TmFromQr](/functions/calendar/tmfromqr) — `TM PASCAL TmFromQr (ppqrCur, pqrMax) QR **ppqrCur; /* Input - pqrCur points to the current QR. Output - pqrCur points to the next QR or is equal to pqrMax if no next QR. */ QR *pqrMax;`
- [TmNextRegular](/functions/calendar/tmnextregular) — `TM PASCAL TmNextRegular (tm) register TM tm;`

## Related

- [SetDayScrollRange](/functions/calendar/setdayscrollrange) (`WIN31/APPS/CALENDAR/CALDAY2.C:26`)
- [AdjustDayScrollRange](/functions/calendar/adjustdayscrollrange) (`WIN31/APPS/CALENDAR/CALDAY2.C:53`)
- [SetDayScrollPos](/functions/calendar/setdayscrollpos) (`WIN31/APPS/CALENDAR/CALDAY2.C:70`)
- [AdjustDayScrollPos](/functions/calendar/adjustdayscrollpos) (`WIN31/APPS/CALENDAR/CALDAY2.C:91`)
- [ItmFromTm](/functions/calendar/itmfromtm) (`WIN31/APPS/CALENDAR/CALDAY2.C:116`)
- [TmFromItm](/functions/calendar/tmfromitm) (`WIN31/APPS/CALENDAR/CALDAY2.C:133`)
- [TmFromQr](/functions/calendar/tmfromqr) (`WIN31/APPS/CALENDAR/CALDAY2.C:222`)
- [TmNextRegular](/functions/calendar/tmnextregular) (`WIN31/APPS/CALENDAR/CALDAY2.C:253`)
