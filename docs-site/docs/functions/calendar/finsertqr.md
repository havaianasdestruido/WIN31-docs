---
title: "FInsertQr function reference · WIN31-docs"
description: "FInsertQr - insert qr into tqr. Defined in WIN31/APPS/CALENDAR/CALTQR.C lines 225 to 262 in the calendar module of WIN31-docs."
keywords: ["FInsertQr", "FInsertQr", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/finsertqr"
sidebar_label: "FInsertQr"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FInsertQr function reference \u00b7 WIN31-docs", "name": "FInsertQr", "description": "FInsertQr - insert qr into tqr. Defined in WIN31/APPS/CALENDAR/CALTQR.C lines 225 to 262 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/finsertqr", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FInsertQr", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/finsertqr"}]}, {"@type": "SoftwareSourceCode", "name": "FInsertQr", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L225-L262"}]}`}</script>
</Head>

# `FInsertQr`

FInsertQr - insert qr into tqr.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L225-L262) |
| Line range | 225–262 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `602fd3b7e5dc3b0f…` |
| Symbol ID | `FInsertQr-7f89b0ed` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L272), lines 272–272

## Signature

```c
BOOL PASCAL FInsertQr (otqr, pqr) WORD otqr; QR *pqr;
```

## Full definition

```c
BOOL PASCAL FInsertQr (otqr, pqr)

WORD otqr;
QR   *pqr;

     {

     BYTE *pbTqr;
     register BYTE *pbSrc;
     BYTE *pbDst;
     WORD cb;
     register DR   *pdr;
     BOOL fOk;

     /* Make sure there's enough room. */
     pdr = PdrLockCur ();
     if (fOk = (cb = pqr -> cb) <= CBTQRMAX - pdr -> cbTqr)
          {
          /* Zero the unused bits. */
          pqr -> reserved = 0;

          pbSrc = (pbTqr = PbTqrFromPdr (pdr)) + otqr;
          pbDst = pbSrc + cb;
          BltByte (pbSrc, pbDst, (WORD)(pbTqr + pdr -> cbTqr - pbSrc));
          BltByte ((BYTE *)(pqr), pbSrc, cb);
          pdr -> cbTqr += cb;
          }
     else
          {
          /* Tell the user the date is full. */
          AlertBox (vszDateIsFull, (char *)NULL,
           MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
          }

     DrUnlockCur ();
     return (fOk);

     }
```

## Description

FInsertQr - insert qr into tqr. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `otqr` | Declared as `otqr`. See the source comment above. |
| `pqr` | Declared as `pqr`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `otqr`, `otqr`, `pqr`, `pdr`.
- Calls detected in the body (see Calls section): `pdrlockcur`, `pbtqrfrompdr`, `bltbyte`, `alertbox`, `drunlockcur`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| AlarmToggle | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L95) | 95 | call | confirmed |
| InsertSpecial | [WIN31/APPS/CALENDAR/CALSPECL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L94) | 94 | call | confirmed |
| StoreQd | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L173) | 173 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L272) | 272 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 95
             Note that FinsertQr puts up the alert.
          */
          if (!FInsertQr (votqrNext, &qrNew))
               return;

```

```c
// File: WIN31/APPS/CALENDAR/CALSPECL.C, line 94
     qrNew.qd [0] = '\0';

     if (FInsertQr (votqrNext, &qrNew))
          {
          /* Adjust up the scroll bar range. */
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 173
               }

          FInsertQr (otqr, (QR *)rgbQrBuf);
          vtld [ln].otqr = otqr;

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 272
VOID PASCAL     AdjustOtqr (int, int);
VOID PASCAL     DeleteQr (WORD);
BOOL PASCAL     FInsertQr (WORD, QR *);
BYTE * PASCAL   PbTqrLock (VOID);
DR   * PASCAL   PdrLockCur (VOID);
```

## Calls

- [AlertBox](/functions/calendar/alertbox) — `int PASCAL AlertBox (szText1, szText2, wStyle) char *szText1; char *szText2; WORD wStyle;`
- [BltByte](/functions/calendar/bltbyte) — `BYTE * PASCAL BltByte (pbSrc, pbDst, cb) BYTE *pbSrc; BYTE *pbDst; WORD cb;`
- [DrUnlockCur](/functions/calendar/drunlockcur) — `VOID PASCAL DrUnlockCur ()`
- [PbTqrFromPdr](/functions/calendar/pbtqrfrompdr) — `BYTE * PASCAL PbTqrFromPdr (pdr) DR *pdr;`
- [PdrLockCur](/functions/calendar/pdrlockcur) — `DR * PASCAL PdrLockCur ()`

## Related

- [FSearchTqr](/functions/calendar/fsearchtqr) (`WIN31/APPS/CALENDAR/CALTQR.C:29`)
- [StoreQd](/functions/calendar/storeqd) (`WIN31/APPS/CALENDAR/CALTQR.C:86`)
- [AdjustOtqr](/functions/calendar/adjustotqr) (`WIN31/APPS/CALENDAR/CALTQR.C:185`)
- [DeleteQr](/functions/calendar/deleteqr) (`WIN31/APPS/CALENDAR/CALTQR.C:201`)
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
