---
title: "DeleteQr function reference · WIN31-docs"
description: "DeleteQr - delete qr from tqr. Defined in WIN31/APPS/CALENDAR/CALTQR.C lines 201 to 220 in the calendar module of WIN31-docs."
keywords: ["DeleteQr", "DeleteQr", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/deleteqr"
sidebar_label: "DeleteQr"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "DeleteQr function reference \u00b7 WIN31-docs", "name": "DeleteQr", "description": "DeleteQr - delete qr from tqr. Defined in WIN31/APPS/CALENDAR/CALTQR.C lines 201 to 220 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/deleteqr", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "DeleteQr", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/deleteqr"}]}, {"@type": "SoftwareSourceCode", "name": "DeleteQr", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L201-L220"}]}`}</script>
</Head>

# `DeleteQr`

DeleteQr - delete qr from tqr.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L201-L220) |
| Line range | 201–220 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `e59fe5601b2f2a97…` |
| Symbol ID | `DeleteQr-e80cc4ab` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L271), lines 271–271

## Signature

```c
VOID PASCAL DeleteQr (otqr) WORD otqr;
```

## Full definition

```c
VOID PASCAL DeleteQr (otqr)

WORD otqr;

     {

     BYTE *pbTqr;
     BYTE *pbSrc;
     BYTE *pbDst;
     WORD cb;
     DR   *pdr;

     pdr = PdrLockCur ();
     pbDst = (pbTqr = PbTqrFromPdr (pdr)) + otqr;
     pbSrc = pbDst + (cb = ((QR *)pbDst) -> cb);
     BltByte (pbSrc, pbDst, (WORD)(pbTqr + pdr -> cbTqr - pbSrc));
     pdr -> cbTqr -= cb;
     DrUnlockCur ();

     }
```

## Description

DeleteQr - delete qr from tqr. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `otqr` | Declared as `otqr`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `otqr`, `otqr`, `pdr`.
- Calls detected in the body (see Calls section): `pdrlockcur`, `pbtqrfrompdr`, `bltbyte`, `drunlockcur`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| AlarmToggle | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L118) | 118 | call | confirmed |
| DeleteSpecial | [WIN31/APPS/CALENDAR/CALSPECL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L134) | 134 | call | confirmed |
| StoreQd | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L147) | 147 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L271) | 271 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 118
                  set and it has a null appointment description.
               */
               DeleteQr (otqr);
               vtld [ln].otqr = OTQRNIL;

```

```c
// File: WIN31/APPS/CALENDAR/CALSPECL.C, line 134

     /* Delete the QR for the special time. */
     DeleteQr (votqrCur);

     if (fAlarm)
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 147

          /* Delete the old QR. */
          DeleteQr (otqr);

          /* In case we don't insert a new qr. */
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 271
VOID PASCAL     StoreQd (VOID);
VOID PASCAL     AdjustOtqr (int, int);
VOID PASCAL     DeleteQr (WORD);
BOOL PASCAL     FInsertQr (WORD, QR *);
BYTE * PASCAL   PbTqrLock (VOID);
```

## Calls

- [BltByte](/functions/calendar/bltbyte) — `BYTE * PASCAL BltByte (pbSrc, pbDst, cb) BYTE *pbSrc; BYTE *pbDst; WORD cb;`
- [DrUnlockCur](/functions/calendar/drunlockcur) — `VOID PASCAL DrUnlockCur ()`
- [PbTqrFromPdr](/functions/calendar/pbtqrfrompdr) — `BYTE * PASCAL PbTqrFromPdr (pdr) DR *pdr;`
- [PdrLockCur](/functions/calendar/pdrlockcur) — `DR * PASCAL PdrLockCur ()`

## Related

- [FSearchTqr](/functions/calendar/fsearchtqr) (`WIN31/APPS/CALENDAR/CALTQR.C:29`)
- [StoreQd](/functions/calendar/storeqd) (`WIN31/APPS/CALENDAR/CALTQR.C:86`)
- [AdjustOtqr](/functions/calendar/adjustotqr) (`WIN31/APPS/CALENDAR/CALTQR.C:185`)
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
