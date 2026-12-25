---
title: "InitTdd function reference · WIN31-docs"
description: "InitTdd - Initialize the tdd. Defined in WIN31/APPS/CALENDAR/CALTDD.C lines 34 to 39 in the calendar module of WIN31-docs."
keywords: ["InitTdd", "InitTdd", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/inittdd"
sidebar_label: "InitTdd"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "InitTdd function reference \u00b7 WIN31-docs", "name": "InitTdd", "description": "InitTdd - Initialize the tdd. Defined in WIN31/APPS/CALENDAR/CALTDD.C lines 34 to 39 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/inittdd", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "InitTdd", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/inittdd"}]}, {"@type": "SoftwareSourceCode", "name": "InitTdd", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L34-L39"}]}`}</script>
</Head>

# `InitTdd`

InitTdd - Initialize the tdd.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALTDD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L34-L39) |
| Line range | 34–39 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `bc0a62f86f4eeaab…` |
| Symbol ID | `InitTdd-95b50fd2` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L327), lines 327–327

## Signature

```c
VOID PASCAL InitTdd ()
```

## Full definition

```c
VOID PASCAL InitTdd ()

     {
     vhlmTdd = LocalReAlloc (vhlmTdd, 0, LMEM_MOVEABLE);
     vcddUsed = vcddAllocated = 0;
     }
```

## Description

InitTdd - Initialize the tdd. */

### Parameters

This function declares no parameters.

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

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CleanSlate | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L896) | 896 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L327) | 327 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 896

     /* Get rid of all entries in the tdd. */
     InitTdd ();

     /* Set all options to their default values. */
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 327

/* From caltdd.c : */
VOID PASCAL     InitTdd (VOID);
BOOL PASCAL     FSearchTdd (DT, int *);
BOOL PASCAL     FGrowTdd (int, int);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [FSearchTdd](/functions/calendar/fsearchtdd) (`WIN31/APPS/CALENDAR/CALTDD.C:48`)
- [FGrowTdd](/functions/calendar/fgrowtdd) (`WIN31/APPS/CALENDAR/CALTDD.C:122`)
- [ShrinkTdd](/functions/calendar/shrinktdd) (`WIN31/APPS/CALENDAR/CALTDD.C:172`)
- [BltByte](/functions/calendar/bltbyte) (`WIN31/APPS/CALENDAR/CALTDD.C:207`)
- [DeleteEmptyDd](/functions/calendar/deleteemptydd) (`WIN31/APPS/CALENDAR/CALTDD.C:255`)
- [TddLock](/functions/calendar/tddlock) (`WIN31/APPS/CALENDAR/CALTDD.C:274`)
- [TddUnlock](/functions/calendar/tddunlock) (`WIN31/APPS/CALENDAR/CALTDD.C:283`)
