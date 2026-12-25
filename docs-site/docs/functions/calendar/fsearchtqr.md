---
title: "FSearchTqr function reference · WIN31-docs"
description: "FSearchTqr */ Defined in WIN31/APPS/CALENDAR/CALTQR.C lines 29 to 77 in the calendar module of WIN31-docs. Signature BOOL PASCAL FSearchTqr (tm) TM tm;."
keywords: ["FSearchTqr", "FSearchTqr", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fsearchtqr"
sidebar_label: "FSearchTqr"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FSearchTqr function reference \u00b7 WIN31-docs", "name": "FSearchTqr", "description": "FSearchTqr */ Defined in WIN31/APPS/CALENDAR/CALTQR.C lines 29 to 77 in the calendar module of WIN31-docs. Signature BOOL PASCAL FSearchTqr (tm) TM tm;.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fsearchtqr", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FSearchTqr", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fsearchtqr"}]}, {"@type": "SoftwareSourceCode", "name": "FSearchTqr", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L29-L77"}]}`}</script>
</Head>

# `FSearchTqr`

FSearchTqr */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L29-L77) |
| Line range | 29–77 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `32902442c5a23b8b…` |
| Symbol ID | `FSearchTqr-6214890b` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L268), lines 268–268

## Signature

```c
BOOL PASCAL FSearchTqr (tm) TM tm;
```

## Full definition

```c
BOOL PASCAL FSearchTqr (tm)

TM   tm;

     {

     BYTE *pbPrev;
     BYTE *pbCur;
     BYTE *pbNext;
     BYTE *pbFirst;
     BYTE *pbMax;
     BOOL fFound;
     DR   *pdr;

     pdr = PdrLockCur ();
     votqrPrev = votqrCur = OTQRNIL;
     votqrNext = pdr -> cbTqr;
     pbMax = (pbCur = pbFirst = PbTqrFromPdr (pdr)) + pdr -> cbTqr;
     fFound = FALSE;

     while (pbCur < pbMax)
          {
          pbNext = pbCur + ((QR *)pbCur) -> cb;

          if (((QR *)pbCur) -> tm == tm)
               {
               votqrCur = pbCur - pbFirst;
               votqrNext = pbNext - pbFirst;
               fFound = TRUE;
               break;
               }

          else if (((QR *)pbCur) -> tm > tm)
               {
               votqrNext = pbCur - pbFirst;
               break;
               }

          pbPrev = pbCur;
          pbCur = pbNext;

          }

     if (pbCur != pbFirst)
          votqrPrev = pbPrev - pbFirst;

     DrUnlockCur ();
     return (fFound);
     }
```

## Description

FSearchTqr */

### Parameters

| Parameter | Notes |
| --- | --- |
| `tm` | Declared as `tm`. See the source comment above. |

### Returns

Returns a value of the declared type `BOOL`.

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
- Global(s) declared for this file referenced by name in the body: `tm`, `pdr`.
- Calls detected in the body (see Calls section): `pdrlockcur`, `pbtqrfrompdr`, `drunlockcur`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| AlarmToggle | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L87) | 87 | call | confirmed |
| FnSpecialTime | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L495) | 495 | call | confirmed |
| FGetNextLd | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L323) | 323 | call | confirmed |
| FGetPrevLd | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L351) | 351 | call | confirmed |
| StoreQd | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L169) | 169 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L268) | 268 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 87
             We call it to set up the insertion point in votqrNext.
          */
          FSearchTqr (tm);

          /* If there's not enough room to insert the new QR,
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 495
			    FALSE == 0.
			 */
			 if (!(FSearchTqr (vtmSpecial) ^ vfInsert))
			      {
			      AlertBox (szError, (char *)NULL,
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 323


     FSearchTqr (tm);
     tmFromTqr = TMNILHIGH;
     if (votqrNext != (pdr = PdrLockCur ()) -> cbTqr)
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 351
     TM   tmInterval;

     FSearchTqr (tm);
     tmFromTqr = TMNILLOW;
     if (votqrPrev != OTQRNIL)
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 169
                  match - so we ignore its return value.
               */
               FSearchTqr (vtld [ln].tm);
               otqr = votqrNext;
               }
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 268
/* From caltqr.c : */

BOOL PASCAL     FSearchTqr (TM);
VOID PASCAL     StoreQd (VOID);
VOID PASCAL     AdjustOtqr (int, int);
```

## Calls

- [DrUnlockCur](/functions/calendar/drunlockcur) — `VOID PASCAL DrUnlockCur ()`
- [PbTqrFromPdr](/functions/calendar/pbtqrfrompdr) — `BYTE * PASCAL PbTqrFromPdr (pdr) DR *pdr;`
- [PdrLockCur](/functions/calendar/pdrlockcur) — `DR * PASCAL PdrLockCur ()`

## Related

- [StoreQd](/functions/calendar/storeqd) (`WIN31/APPS/CALENDAR/CALTQR.C:86`)
- [AdjustOtqr](/functions/calendar/adjustotqr) (`WIN31/APPS/CALENDAR/CALTQR.C:185`)
- [DeleteQr](/functions/calendar/deleteqr) (`WIN31/APPS/CALENDAR/CALTQR.C:201`)
- [FInsertQr](/functions/calendar/finsertqr) (`WIN31/APPS/CALENDAR/CALTQR.C:225`)
- [PbTqrLock](/functions/calendar/pbtqrlock) (`WIN31/APPS/CALENDAR/CALTQR.C:269`)
- [PdrLockCur](/functions/calendar/pdrlockcur) (`WIN31/APPS/CALENDAR/CALTQR.C:283`)
- [DrUnlockCur](/functions/calendar/drunlockcur) (`WIN31/APPS/CALENDAR/CALTQR.C:294`)
- [PdrLock](/functions/calendar/pdrlock) (`WIN31/APPS/CALENDAR/CALTQR.C:305`)
- [DrUnlock](/functions/calendar/drunlock) (`WIN31/APPS/CALENDAR/CALTQR.C:316`)
- [PbTqrFromPdr](/functions/calendar/pbtqrfrompdr) (`WIN31/APPS/CALENDAR/CALTQR.C:329`)
- [StoreNotes](/functions/calendar/storenotes) (`WIN31/APPS/CALENDAR/CALTQR.C:343`)
- [SetNotesEc](/functions/calendar/setnotesec) (`WIN31/APPS/CALENDAR/CALTQR.C:420`)
- [EcNotification](/functions/calendar/ecnotification) (`WIN31/APPS/CALENDAR/CALTQR.C:476`)
- [PruneEcText](/functions/calendar/pruneectext) (`WIN31/APPS/CALENDAR/CALTQR.C:609`)
