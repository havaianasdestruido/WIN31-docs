---
title: "PdrLock function reference · WIN31-docs"
description: "PdrLock - lock and return a pointer to the specified DR. Defined in WIN31/APPS/CALENDAR/CALTQR.C lines 305 to 311 in the calendar module of WIN31-docs."
keywords: ["PdrLock", "PdrLock", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/pdrlock"
sidebar_label: "PdrLock"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "PdrLock function reference \u00b7 WIN31-docs", "name": "PdrLock", "description": "PdrLock - lock and return a pointer to the specified DR. Defined in WIN31/APPS/CALENDAR/CALTQR.C lines 305 to 311 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/pdrlock", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "PdrLock", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/pdrlock"}]}, {"@type": "SoftwareSourceCode", "name": "PdrLock", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L305-L311"}]}`}</script>
</Head>

# `PdrLock`

PdrLock - lock and return a pointer to the specified DR.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L305-L311) |
| Line range | 305–311 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `7995b41801119f0c…` |
| Symbol ID | `PdrLock-5256a182` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L276), lines 276–276

## Signature

```c
DR * PASCAL PdrLock (idr) int idr;
```

## Full definition

```c
DR   * PASCAL PdrLock (idr)

int  idr;

     {
     return ((DR *)LocalLock (vrghlmDr [idr]));
     }
```

## Description

PdrLock - lock and return a pointer to the specified DR. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `idr` | Declared as `idr`. See the source comment above. |

### Returns

Returns a value of the declared type `DR * PASCAL`.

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
- Global(s) declared for this file referenced by name in the body: `idr`, `idr`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| GetNextAlarm | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L406) | 406 | call | confirmed |
| IdrFree | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L481) | 481 | call | confirmed |
| ReadTempDr | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L502) | 502 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L383) | 383 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L391) | 391 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L406) | 406 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L443) | 443 | call | confirmed |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L268) | 268 | call | confirmed |
| Reconnect | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L455) | 455 | call | confirmed |
| FFlushDr | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L555) | 555 | call | confirmed |
| CleanSlate | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L891) | 891 | call | confirmed |
| PrintDate | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L398) | 398 | call | confirmed |
| Remove | [WIN31/APPS/CALENDAR/CALREM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L139) | 139 | call | confirmed |
| PdrLockCur | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L287) | 287 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L276) | 276 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 406
               }

          pqr = (QR *)PbTqrFromPdr (PdrLock (idr));

          for ( ; cAlarms; pqr = (QR *)((BYTE *)pqr + pqr -> cb))
```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 481
          {
          idr--;
          dt = PdrLock (idr) -> dt;
          DrUnlock (idr);
          }
```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 502
     register DR *pdr;

     pdr = PdrLock (idr);

     if (!FReadDrFromFile (TRUE, pdr, dl))
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 383
          {
          idrKickOut--;
          dtKickOut = PdrLock (idrKickOut) -> dt;
          DrUnlock (idrKickOut);
          }
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 391
          {
          /* We must kick out a date to free up a DR. */
          pdr = PdrLock (idrKickOut);
          if (!FFreeUpDr (pdr, &dlKickOut))
               {
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 406
          }

     pdr = PdrLock (idrNew);
     if (dlTarget == DLNIL)
          {
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 443
          {
          /* We kicked out a date.  Mark that DR free. */
          PdrLock (idrKickOut) -> dt = DTNIL;
          DrUnlock (idrKickOut);

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 268
     /* Find a free DR to use as a buffer, and lock it.  */
     idr = IdrFree ();
     pdr = PdrLock (idr);


```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 455
          {
          /* Get a pointer to the DR. */
          pdr = PdrLock (idr);

          /* Skip over DRs that are not in use. */
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 555
          {
          /* Get a pointer to the DR. */
          pdr = PdrLock (idr);

          /* Skip over DRs that are not in use. */
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 891
     for (i = 0; i < CDR; i++)
          {
          PdrLock (i) -> dt = DTNIL;
          DrUnlock (i);
          }
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 398
     vclnDate = 0;

     pdr = PdrLock (idr);
     fFirstLine = TRUE;
     fFirstPM = TRUE;
```

```c
// File: WIN31/APPS/CALENDAR/CALREM.C, line 139
          {
          /* Get a pointer to the DR. */
          pdr = PdrLock (idr);

          if (pdr -> dt >= vdtFrom && pdr -> dt <= vdtTo)
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 287
     {

     return (PdrLock (vidrCur));

     }
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 276
DR   * PASCAL   PdrLockCur (VOID);
VOID PASCAL     DrUnlockCur (VOID);
DR   * PASCAL   PdrLock (int);
VOID PASCAL     DrUnlock (int);
BYTE * PASCAL   PbTqrFromPdr (DR *);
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
- [DrUnlock](/functions/calendar/drunlock) (`WIN31/APPS/CALENDAR/CALTQR.C:316`)
- [PbTqrFromPdr](/functions/calendar/pbtqrfrompdr) (`WIN31/APPS/CALENDAR/CALTQR.C:329`)
- [StoreNotes](/functions/calendar/storenotes) (`WIN31/APPS/CALENDAR/CALTQR.C:343`)
- [SetNotesEc](/functions/calendar/setnotesec) (`WIN31/APPS/CALENDAR/CALTQR.C:420`)
- [EcNotification](/functions/calendar/ecnotification) (`WIN31/APPS/CALENDAR/CALTQR.C:476`)
- [PruneEcText](/functions/calendar/pruneectext) (`WIN31/APPS/CALENDAR/CALTQR.C:609`)
