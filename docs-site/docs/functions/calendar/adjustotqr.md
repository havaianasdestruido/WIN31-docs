---
title: "AdjustOtqr function reference · WIN31-docs"
description: "AdjustOtqr */ Defined in WIN31/APPS/CALENDAR/CALTQR.C lines 185 to 196 in the calendar module of WIN31-docs. Signature VOID PASCAL AdjustOtqr (ln, cb) int ln"
keywords: ["AdjustOtqr", "AdjustOtqr", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/adjustotqr"
sidebar_label: "AdjustOtqr"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "AdjustOtqr function reference \u00b7 WIN31-docs", "name": "AdjustOtqr", "description": "AdjustOtqr */ Defined in WIN31/APPS/CALENDAR/CALTQR.C lines 185 to 196 in the calendar module of WIN31-docs. Signature VOID PASCAL AdjustOtqr (ln, cb) int ln", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/adjustotqr", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "AdjustOtqr", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/adjustotqr"}]}, {"@type": "SoftwareSourceCode", "name": "AdjustOtqr", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L185-L196"}]}`}</script>
</Head>

# `AdjustOtqr`

AdjustOtqr */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L185-L196) |
| Line range | 185–196 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `78bbd60d5f00fe4a…` |
| Symbol ID | `AdjustOtqr-e9e39627` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L270), lines 270–270

## Signature

```c
VOID PASCAL AdjustOtqr (ln, cb) int ln; /* otqr starting with vtld [ln + 1] are adjusted. */ int cb; /* The amount to adjust the otqr by (can be negative). */
```

## Full definition

```c
VOID PASCAL AdjustOtqr (ln, cb)

int  ln;            /* otqr starting with vtld [ln + 1] are adjusted. */
int  cb;            /* The amount to adjust the otqr by (can be negative). */

     {
     while (++ln < vcln)
          {
          if (vtld [ln].otqr != OTQRNIL)
               vtld [ln].otqr += cb;
          }
     }
```

## Description

AdjustOtqr */

### Parameters

| Parameter | Notes |
| --- | --- |
| `ln` | Declared as `ln`. See the source comment above. |
| `cb` | Declared as `cb`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `ln`, `otqr`, `otqr`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| AlarmToggle | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L101) | 101 | call | confirmed |
| AlarmToggle | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L122) | 122 | call | confirmed |
| StoreQd | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L153) | 153 | call | confirmed |
| StoreQd | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L177) | 177 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L270) | 270 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 101

          /* Adjust up the otqrs in the tld beyond the current ln. */
          AdjustOtqr (ln, CBQRHEAD + 1);
          }

```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 122

               /* Adjust down the otqrs in the tld beyond the current ln. */
               AdjustOtqr (ln, -(CBQRHEAD + 1));
               }
          }
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 153

          /* Adjust down the otqrs in the tld beyond the current ln. */
          AdjustOtqr (ln, -((QR *)rgbQrBuf) -> cb);
          }

```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 177

          /* Adjust up the otqrs in the tld beyond the current ln. */
          AdjustOtqr (ln, ((QR *)rgbQrBuf) -> cb);

          }
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 270
BOOL PASCAL     FSearchTqr (TM);
VOID PASCAL     StoreQd (VOID);
VOID PASCAL     AdjustOtqr (int, int);
VOID PASCAL     DeleteQr (WORD);
BOOL PASCAL     FInsertQr (WORD, QR *);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [FSearchTqr](/functions/calendar/fsearchtqr) (`WIN31/APPS/CALENDAR/CALTQR.C:29`)
- [StoreQd](/functions/calendar/storeqd) (`WIN31/APPS/CALENDAR/CALTQR.C:86`)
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
