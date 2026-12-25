---
title: "PbTqrFromPdr function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALTQR.C, lines 329–335. Defined in WIN31/APPS/CALENDAR/CALTQR.C lines 329 to 335 in the calendar module of WIN31-docs."
keywords: ["PbTqrFromPdr", "PbTqrFromPdr", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/pbtqrfrompdr"
sidebar_label: "PbTqrFromPdr"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "PbTqrFromPdr function reference \u00b7 WIN31-docs", "name": "PbTqrFromPdr", "description": "Function defined in WIN31/APPS/CALENDAR/CALTQR.C, lines 329\u2013335. Defined in WIN31/APPS/CALENDAR/CALTQR.C lines 329 to 335 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/pbtqrfrompdr", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "PbTqrFromPdr", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/pbtqrfrompdr"}]}, {"@type": "SoftwareSourceCode", "name": "PbTqrFromPdr", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L329-L335"}]}`}</script>
</Head>

# `PbTqrFromPdr`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALTQR.C, lines 329–335.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L329-L335) |
| Line range | 329–335 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `1d9d1fb1d7bc4097…` |
| Symbol ID | `PbTqrFromPdr-af4386bc` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L278), lines 278–278

## Signature

```c
BYTE * PASCAL PbTqrFromPdr (pdr) DR *pdr;
```

## Full definition

```c
BYTE * PASCAL PbTqrFromPdr (pdr)

DR   *pdr;

     {
     return ((BYTE *)pdr + CBDRHEAD + pdr -> cbNotes);
     }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `pdr` | Declared in the signature as `pdr`. No further role is stated in the source comments. |

### Returns

Returns a value of the declared type `BYTE * PASCAL`.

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

- Summary marked **Inferred** from the file header/signature only — no descriptive comment precedes this definition.
- Global(s) declared for this file referenced by name in the body: `pdr`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| GetNextAlarm | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L406) | 406 | call | confirmed |
| FGetNextLd | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L326) | 326 | call | confirmed |
| MapTmAndItm | [WIN31/APPS/CALENDAR/CALDAY2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L173) | 173 | call | confirmed |
| PrintDate | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L401) | 401 | call | confirmed |
| DeleteSpecial | [WIN31/APPS/CALENDAR/CALSPECL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L128) | 128 | call | confirmed |
| FSearchTqr | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L46) | 46 | call | confirmed |
| DeleteQr | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L214) | 214 | call | confirmed |
| FInsertQr | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L246) | 246 | call | confirmed |
| PbTqrLock | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L276) | 276 | call | confirmed |
| StoreNotes | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L394) | 394 | call | confirmed |
| EcNotification | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L514) | 514 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L278) | 278 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 406
               }

          pqr = (QR *)PbTqrFromPdr (PdrLock (idr));

          for ( ; cAlarms; pqr = (QR *)((BYTE *)pqr + pqr -> cb))
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 326
     tmFromTqr = TMNILHIGH;
     if (votqrNext != (pdr = PdrLockCur ()) -> cbTqr)
	  tmFromTqr = ((QR *)(PbTqrFromPdr (pdr) + votqrNext)) -> tm;
     DrUnlockCur ();

```

```c
// File: WIN31/APPS/CALENDAR/CALDAY2.C, line 173
     /* Lock the DR, and get First and Max pointers for the tqr. */
     pdr = PdrLockCur ();
     pqrMax = (QR *)((BYTE *)(pqrCur = (QR *)PbTqrFromPdr (pdr))
      + pdr -> cbTqr);

```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 401
     fFirstLine = TRUE;
     fFirstPM = TRUE;
     for (pqrMax = (QR *)((BYTE *)(pqr = (QR *)PbTqrFromPdr (pdr))
      + pdr -> cbTqr); pqr < pqrMax; pqr = (QR *)((BYTE *)pqr + pqr -> cb))
	  {
```

```c
// File: WIN31/APPS/CALENDAR/CALSPECL.C, line 128

     /* Before deleting the QR, see if it had an alarm. */
     fAlarm = ((QR *)(PbTqrFromPdr (pdr = PdrLockCur ()) + votqrCur))
      -> fAlarm;
     ftTemp.dt = pdr -> dt;
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 46
     votqrPrev = votqrCur = OTQRNIL;
     votqrNext = pdr -> cbTqr;
     pbMax = (pbCur = pbFirst = PbTqrFromPdr (pdr)) + pdr -> cbTqr;
     fFound = FALSE;

```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 214

     pdr = PdrLockCur ();
     pbDst = (pbTqr = PbTqrFromPdr (pdr)) + otqr;
     pbSrc = pbDst + (cb = ((QR *)pbDst) -> cb);
     BltByte (pbSrc, pbDst, (WORD)(pbTqr + pdr -> cbTqr - pbSrc));
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 246
          pqr -> reserved = 0;

          pbSrc = (pbTqr = PbTqrFromPdr (pdr)) + otqr;
          pbDst = pbSrc + cb;
          BltByte (pbSrc, pbDst, (WORD)(pbTqr + pdr -> cbTqr - pbSrc));
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 276

     pdr = PdrLockCur ();
     return (PbTqrFromPdr (pdr));

     }
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 394
             up or down.  Note that the same length case works OK too.
          */
          BltByte (PbTqrFromPdr (pdr), PbTqrFromPdr (pdr) + cbMore,
           pdr -> cbTqr);

```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 514
                              */
                              vcbEcTextMax +=
                               ((QR *)(PbTqrFromPdr (pdr) + otqr)) -> cb;
                              }
                         DrUnlockCur ();
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 278
DR   * PASCAL   PdrLock (int);
VOID PASCAL     DrUnlock (int);
BYTE * PASCAL   PbTqrFromPdr (DR *);
VOID PASCAL     StoreNotes (VOID);
VOID PASCAL     SetNotesEc (VOID);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [FSearchTqr](/functions/calendar/fsearchtqr) (`WIN31/APPS/CALENDAR/CALTQR.C:29`)
- [StoreQd](/functions/calendar/storeqd) (`WIN31/APPS/CALENDAR/CALTQR.C:86`)
- [AdjustOtqr](/functions/calendar/adjustotqr) (`WIN31/APPS/CALENDAR/CALTQR.C:185`)
- [DeleteQr](/functions/calendar/deleteqr) (`WIN31/APPS/CALENDAR/CALTQR.C:201`)
- [FInsertQr](/functions/calendar/finsertqr) (`WIN31/APPS/CALENDAR/CALTQR.C:225`)
- [PbTqrLock](/functions/calendar/pbtqrlock) (`WIN31/APPS/CALENDAR/CALTQR.C:269`)
- [PdrLockCur](/functions/calendar/pdrlockcur) (`WIN31/APPS/CALENDAR/CALTQR.C:283`)
- [DrUnlockCur](/functions/calendar/drunlockcur) (`WIN31/APPS/CALENDAR/CALTQR.C:294`)
- [PdrLock](/functions/calendar/pdrlock) (`WIN31/APPS/CALENDAR/CALTQR.C:305`)
- [DrUnlock](/functions/calendar/drunlock) (`WIN31/APPS/CALENDAR/CALTQR.C:316`)
- [StoreNotes](/functions/calendar/storenotes) (`WIN31/APPS/CALENDAR/CALTQR.C:343`)
- [SetNotesEc](/functions/calendar/setnotesec) (`WIN31/APPS/CALENDAR/CALTQR.C:420`)
- [EcNotification](/functions/calendar/ecnotification) (`WIN31/APPS/CALENDAR/CALTQR.C:476`)
- [PruneEcText](/functions/calendar/pruneectext) (`WIN31/APPS/CALENDAR/CALTQR.C:609`)
