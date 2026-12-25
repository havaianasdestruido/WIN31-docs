---
title: "DrUnlock function reference · WIN31-docs"
description: "DrUnlock - unlock the specified DR. Defined in WIN31/APPS/CALENDAR/CALTQR.C lines 316 to 322 in the calendar module of WIN31-docs."
keywords: ["DrUnlock", "DrUnlock", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/drunlock"
sidebar_label: "DrUnlock"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "DrUnlock function reference \u00b7 WIN31-docs", "name": "DrUnlock", "description": "DrUnlock - unlock the specified DR. Defined in WIN31/APPS/CALENDAR/CALTQR.C lines 316 to 322 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/drunlock", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "DrUnlock", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/drunlock"}]}, {"@type": "SoftwareSourceCode", "name": "DrUnlock", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L316-L322"}]}`}</script>
</Head>

# `DrUnlock`

DrUnlock - unlock the specified DR.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L316-L322) |
| Line range | 316–322 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `a0cb2a175bcd1811…` |
| Symbol ID | `DrUnlock-5a11ed7a` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L277), lines 277–277

## Signature

```c
VOID PASCAL DrUnlock (idr) int idr;
```

## Full definition

```c
VOID PASCAL DrUnlock (idr)

int  idr;

     {
     LocalUnlock (vrghlmDr [idr]);
     }
```

## Description

DrUnlock - unlock the specified DR. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `idr` | Declared as `idr`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `idr`, `idr`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| GetNextAlarm | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L426) | 426 | call | confirmed |
| GetNextAlarm | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L451) | 451 | call | confirmed |
| IdrFree | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L482) | 482 | call | confirmed |
| ReadTempDr | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L513) | 513 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L384) | 384 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L397) | 397 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L403) | 403 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L418) | 418 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L436) | 436 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L444) | 444 | call | confirmed |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L281) | 281 | call | confirmed |
| Reconnect | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L477) | 477 | call | confirmed |
| FFlushDr | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L617) | 617 | call | confirmed |
| CleanSlate | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L892) | 892 | call | confirmed |
| PrintDate | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L545) | 545 | call | confirmed |
| PrintDate | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L548) | 548 | call | confirmed |
| Remove | [WIN31/APPS/CALENDAR/CALREM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L145) | 145 | call | confirmed |
| DrUnlockCur | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L298) | 298 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L277) | 277 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 426
                              */
                              vftAlarmNext = ftTemp;
                              DrUnlock (idr);
                              goto Exit0;
                              }
```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 451
               }

          DrUnlock (idr);

          }
```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 482
          idr--;
          dt = PdrLock (idr) -> dt;
          DrUnlock (idr);
          }
     while (dt != DTNIL);
```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 513
     */
     pdr -> dt = DTNIL;
     DrUnlock (idr);

     }
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 384
          idrKickOut--;
          dtKickOut = PdrLock (idrKickOut) -> dt;
          DrUnlock (idrKickOut);
          }
     while (idrKickOut == idrNew || dtKickOut == vftCur.dt);
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 397
                  it is still empty, so we will get rid of it if so.
               */
               DrUnlock (idrKickOut);
               DeleteEmptyDd (itdd);
               CalSetFocus (hwndFocus);
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 403
               }
          pdr -> fDirty = FALSE;
          DrUnlock (idrKickOut);
          }

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 418
               /* Mark the DR as still not in use. */
               pdr -> dt = DTNIL;
               DrUnlock (idrNew);

               /* If we just created the DD for the target date,
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 436
     pdr -> dt = dtTarget;
     pdr -> fDirty = FALSE;
     DrUnlock (idrNew);
     (TddLock () + itdd) -> idr = idrNew;
     TddUnlock ();
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 444
          /* We kicked out a date.  Mark that DR free. */
          PdrLock (idrKickOut) -> dt = DTNIL;
          DrUnlock (idrKickOut);

          /* Search for the DD of the date we kicked out.  It's OK to
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 281
     */
     pdr -> dt = DTNIL;
     DrUnlock (idr);

     /* If dates were copied OK, then try to write the header.  If either
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 477
               }

          DrUnlock (idr);
          }

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 617

          /* Unlock the DR. */
          DrUnlock (idr);
          }

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 892
          {
          PdrLock (i) -> dt = DTNIL;
          DrUnlock (i);
          }

```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 545
	       }
	  }
     DrUnlock (idr);
     return TRUE;
error0:
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 548
     return TRUE;
error0:
     DrUnlock(idr);
     return FALSE;
     }
```

```c
// File: WIN31/APPS/CALENDAR/CALREM.C, line 145

          /* Unlock the DR. */
          DrUnlock (idr);
          }

```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 298
     {

     DrUnlock (vidrCur);

     }
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 277
VOID PASCAL     DrUnlockCur (VOID);
DR   * PASCAL   PdrLock (int);
VOID PASCAL     DrUnlock (int);
BYTE * PASCAL   PbTqrFromPdr (DR *);
VOID PASCAL     StoreNotes (VOID);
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
- [PbTqrFromPdr](/functions/calendar/pbtqrfrompdr) (`WIN31/APPS/CALENDAR/CALTQR.C:329`)
- [StoreNotes](/functions/calendar/storenotes) (`WIN31/APPS/CALENDAR/CALTQR.C:343`)
- [SetNotesEc](/functions/calendar/setnotesec) (`WIN31/APPS/CALENDAR/CALTQR.C:420`)
- [EcNotification](/functions/calendar/ecnotification) (`WIN31/APPS/CALENDAR/CALTQR.C:476`)
- [PruneEcText](/functions/calendar/pruneectext) (`WIN31/APPS/CALENDAR/CALTQR.C:609`)
