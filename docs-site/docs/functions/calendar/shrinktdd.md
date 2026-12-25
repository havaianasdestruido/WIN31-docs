---
title: "ShrinkTdd function reference · WIN31-docs"
description: "ShrinkTdd - Shrink the tdd by the specified number of DD. Defined in WIN31/APPS/CALENDAR/CALTDD.C lines 172 to 202 in the calendar module of WIN31-docs."
keywords: ["ShrinkTdd", "ShrinkTdd", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/shrinktdd"
sidebar_label: "ShrinkTdd"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "ShrinkTdd function reference \u00b7 WIN31-docs", "name": "ShrinkTdd", "description": "ShrinkTdd - Shrink the tdd by the specified number of DD. Defined in WIN31/APPS/CALENDAR/CALTDD.C lines 172 to 202 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/shrinktdd", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "ShrinkTdd", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/shrinktdd"}]}, {"@type": "SoftwareSourceCode", "name": "ShrinkTdd", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L172-L202"}]}`}</script>
</Head>

# `ShrinkTdd`

ShrinkTdd - Shrink the tdd by the specified number of DD.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALTDD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L172-L202) |
| Line range | 172–202 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `a35070d05f854743…` |
| Symbol ID | `ShrinkTdd-a162220c` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L330), lines 330–330

## Signature

```c
VOID PASCAL ShrinkTdd (itdd, cdd) int itdd; /* The index of the first DD to be deleted. */ int cdd; /* The number of DD to be deleted. */
```

## Full definition

```c
VOID PASCAL ShrinkTdd (itdd, cdd)

int  itdd;               /* The index of the first DD to be deleted. */
int  cdd;                /* The number of DD to be deleted. */

     {

     register DD   *pdd;
     register int  cddAllocatedNew;

     /* Lock the tdd, and get a pointer to the deletion point. */
     pdd = TddLock () + itdd;

     /* Block transfer down all dd beyond the deletion point. */
     BltByte ((BYTE *)(pdd + cdd), (BYTE *)pdd,
      (WORD)(sizeof (DD) * (vcddUsed - (itdd + cdd))));

     /* Adjust the count of dd. */
     vcddUsed -= cdd;

     TddUnlock ();

     if (vcddAllocated > (cddAllocatedNew = vcddUsed + CDDEXTRA))
          {
          /* There's more than CDDEXTRA free DDs now, so free up the
             extra ones.
          */
          LocalReAlloc (vhlmTdd, (vcddAllocated = cddAllocatedNew)
           * sizeof (DD), LMEM_MOVEABLE);
          }
     }
```

## Description

ShrinkTdd - Shrink the tdd by the specified number of DD. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `itdd` | Declared as `itdd`. See the source comment above. |
| `cdd` | Declared as `cdd`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `itdd`, `cdd`, `itdd`, `cdd`, `itdd`.
- Calls detected in the body (see Calls section): `tddlock`, `bltbyte`, `tddunlock`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| Remove | [WIN31/APPS/CALENDAR/CALREM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L149) | 149 | call | confirmed |
| DeleteEmptyDd | [WIN31/APPS/CALENDAR/CALTDD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L268) | 268 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L330) | 330 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALREM.C, line 149

     /* Get rid of the dates. */
     ShrinkTdd (vitddFirst, vitddMax - vitddFirst);

     /* It's possible that the armed alarm has just been wiped out.  If so,
```

```c
// File: WIN31/APPS/CALENDAR/CALTDD.C, line 268
     TddUnlock ();
     if (fEmpty)
          ShrinkTdd (itdd, 1);
     }

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 330
BOOL PASCAL     FSearchTdd (DT, int *);
BOOL PASCAL     FGrowTdd (int, int);
VOID PASCAL     ShrinkTdd (int, int);
BYTE * PASCAL   BltByte (BYTE *, BYTE *, WORD);
VOID PASCAL     DeleteEmptyDd (int);
```

## Calls

- [BltByte](/functions/calendar/bltbyte) — `BYTE * PASCAL BltByte (pbSrc, pbDst, cb) BYTE *pbSrc; BYTE *pbDst; WORD cb;`
- [TddLock](/functions/calendar/tddlock) — `DD * PASCAL TddLock ()`
- [TddUnlock](/functions/calendar/tddunlock) — `VOID PASCAL TddUnlock ()`

## Related

- [InitTdd](/functions/calendar/inittdd) (`WIN31/APPS/CALENDAR/CALTDD.C:34`)
- [FSearchTdd](/functions/calendar/fsearchtdd) (`WIN31/APPS/CALENDAR/CALTDD.C:48`)
- [FGrowTdd](/functions/calendar/fgrowtdd) (`WIN31/APPS/CALENDAR/CALTDD.C:122`)
- [BltByte](/functions/calendar/bltbyte) (`WIN31/APPS/CALENDAR/CALTDD.C:207`)
- [DeleteEmptyDd](/functions/calendar/deleteemptydd) (`WIN31/APPS/CALENDAR/CALTDD.C:255`)
- [TddLock](/functions/calendar/tddlock) (`WIN31/APPS/CALENDAR/CALTDD.C:274`)
- [TddUnlock](/functions/calendar/tddunlock) (`WIN31/APPS/CALENDAR/CALTDD.C:283`)
