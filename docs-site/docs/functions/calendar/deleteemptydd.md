---
title: "DeleteEmptyDd function reference · WIN31-docs"
description: "DeleteEmptyDd - delete DD from tdd if the DD is \"empty\". Defined in WIN31/APPS/CALENDAR/CALTDD.C lines 255 to 269 in the calendar module of WIN31-docs."
keywords: ["DeleteEmptyDd", "DeleteEmptyDd", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/deleteemptydd"
sidebar_label: "DeleteEmptyDd"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "DeleteEmptyDd function reference \u00b7 WIN31-docs", "name": "DeleteEmptyDd", "description": "DeleteEmptyDd - delete DD from tdd if the DD is \"empty\". Defined in WIN31/APPS/CALENDAR/CALTDD.C lines 255 to 269 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/deleteemptydd", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "DeleteEmptyDd", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/deleteemptydd"}]}, {"@type": "SoftwareSourceCode", "name": "DeleteEmptyDd", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L255-L269"}]}`}</script>
</Head>

# `DeleteEmptyDd`

DeleteEmptyDd - delete DD from tdd if the DD is "empty".

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALTDD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L255-L269) |
| Line range | 255–269 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `8c93d33dfd7f429c…` |
| Symbol ID | `DeleteEmptyDd-b983ae6a` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L332), lines 332–332

## Signature

```c
VOID PASCAL DeleteEmptyDd (itdd) int itdd;
```

## Full definition

```c
VOID PASCAL DeleteEmptyDd (itdd)

int  itdd;

     {

     register DD *pdd;
     register BOOL fEmpty;

     pdd = TddLock () + itdd;
     fEmpty = !pdd -> fMarked && pdd -> dl == DLNIL && pdd -> idr == IDRNIL;
     TddUnlock ();
     if (fEmpty)
          ShrinkTdd (itdd, 1);
     }
```

## Description

DeleteEmptyDd - delete DD from tdd if the DD is "empty". The DD is "empty" if the date is not marked and it has no longer has any data (on disk or in memory). Note that it cannot have any alarms if there are no Qrs for it, so there is no need to check cAlarms. If it is empty, get rid of the DD.

### Parameters

| Parameter | Notes |
| --- | --- |
| `itdd` | Declared as `itdd`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `itdd`, `itdd`, `itdd`.
- Calls detected in the body (see Calls section): `tddlock`, `tddunlock`, `shrinktdd`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L398) | 398 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L423) | 423 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L461) | 461 | call | confirmed |
| FFlushDr | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L592) | 592 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L332) | 332 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 398
               */
               DrUnlock (idrKickOut);
               DeleteEmptyDd (itdd);
               CalSetFocus (hwndFocus);
               return (FALSE);
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 423
                  it is still empty, so we will get rid of it if so.
               */
               DeleteEmptyDd (itdd);
               CalSetFocus (hwndFocus);
               return (FALSE);
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 461

          /* Get rid of the DD of the kicked out date if it's "empty". */
          DeleteEmptyDd (itdd);
          }

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 592
                       will only be to make the tdd smaller.
                    */
                    DeleteEmptyDd (itdd);
                    }
               else
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 332
VOID PASCAL     ShrinkTdd (int, int);
BYTE * PASCAL   BltByte (BYTE *, BYTE *, WORD);
VOID PASCAL     DeleteEmptyDd (int);
DD   * PASCAL   TddLock (VOID);
VOID PASCAL     TddUnlock (VOID);
```

## Calls

- [ShrinkTdd](/functions/calendar/shrinktdd) — `VOID PASCAL ShrinkTdd (itdd, cdd) int itdd; /* The index of the first DD to be deleted. */ int cdd; /* The number of DD to be deleted. */`
- [TddLock](/functions/calendar/tddlock) — `DD * PASCAL TddLock ()`
- [TddUnlock](/functions/calendar/tddunlock) — `VOID PASCAL TddUnlock ()`

## Related

- [InitTdd](/functions/calendar/inittdd) (`WIN31/APPS/CALENDAR/CALTDD.C:34`)
- [FSearchTdd](/functions/calendar/fsearchtdd) (`WIN31/APPS/CALENDAR/CALTDD.C:48`)
- [FGrowTdd](/functions/calendar/fgrowtdd) (`WIN31/APPS/CALENDAR/CALTDD.C:122`)
- [ShrinkTdd](/functions/calendar/shrinktdd) (`WIN31/APPS/CALENDAR/CALTDD.C:172`)
- [BltByte](/functions/calendar/bltbyte) (`WIN31/APPS/CALENDAR/CALTDD.C:207`)
- [TddLock](/functions/calendar/tddlock) (`WIN31/APPS/CALENDAR/CALTDD.C:274`)
- [TddUnlock](/functions/calendar/tddunlock) (`WIN31/APPS/CALENDAR/CALTDD.C:283`)
