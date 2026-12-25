---
title: "ResizeWindow function reference · WIN31-docs"
description: "Function prototype (no definition in this file) defined in WIN31/APPS/CALENDAR/CALINIT.C, lines Defined in WIN31/APPS/CALENDAR/CALINIT.C lines 18 to 18 in the"
keywords: ["ResizeWindow", "ResizeWindow", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/resizewindow"
sidebar_label: "ResizeWindow"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "ResizeWindow function reference \u00b7 WIN31-docs", "name": "ResizeWindow", "description": "Function prototype (no definition in this file) defined in WIN31/APPS/CALENDAR/CALINIT.C, lines Defined in WIN31/APPS/CALENDAR/CALINIT.C lines 18 to 18 in the", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/resizewindow", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "ResizeWindow", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/resizewindow"}]}, {"@type": "SoftwareSourceCode", "name": "ResizeWindow", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L18"}]}`}</script>
</Head>

# `ResizeWindow`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function prototype (no definition in this file) defined in WIN31/APPS/CALENDAR/CALINIT.C, lines 18–18.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L18) |
| Line range | 18–18 |
| Module | [calendar](/modules/calendar) |
| Linkage | external (prototype, no definition in this file) |
| Kind | prototype |
| Build conditions | None detected |
| Source hash (SHA-256) | `690dfef9f59f07bb…` |
| Symbol ID | `ResizeWindow-61b358f8` |

## Signature

```c
FAR ResizeWindow ( HWND )
```

## Declaration

_External prototype: no definition was found in the documented scope._

```c
FAR ResizeWindow ( HWND );
```

## Description

No descriptive comment precedes this function prototype (no definition in this file) in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `HWND` | Unnamed parameter declared as `HWND`. |

### Returns

Prototype only: the return type comes from the declaration; see the linked definition page if one exists in this documentation set.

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

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L18) | 18 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L645) | 645 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 18
#include "cal.h"
#include "shellapi.h"
HWND PASCAL FAR ResizeWindow ( HWND );

extern int PASCAL cchLongDateMax;
```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 645

    /* Resize the window for international menus is necessary */
    vhwnd0 = ResizeWindow ( vhwnd0 );

    /* Make the windows visible. */
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [DeletePrintHandles](/functions/calendar/deleteprinthandles) (`WIN31/APPS/CALENDAR/CALINIT.C:31`)
- [CalInit](/functions/calendar/calinit) (`WIN31/APPS/CALENDAR/CALINIT.C:41`)
- [ProcessShellOptions](/functions/calendar/processshelloptions) (`WIN31/APPS/CALENDAR/CALINIT.C:653`)
- [AllocDr](/functions/calendar/allocdr) (`WIN31/APPS/CALENDAR/CALINIT.C:718`)
- [LoadBitmaps](/functions/calendar/loadbitmaps) (`WIN31/APPS/CALENDAR/CALINIT.C:736`)
- [DeleteBitmaps](/functions/calendar/deletebitmaps) (`WIN31/APPS/CALENDAR/CALINIT.C:749`)
- [CalTerminate](/functions/calendar/calterminate) (`WIN31/APPS/CALENDAR/CALINIT.C:764`)
