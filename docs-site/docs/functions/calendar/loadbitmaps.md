---
title: "LoadBitmaps function reference · WIN31-docs"
description: "Return TRUE iff all bitmaps loaded. Defined in WIN31/APPS/CALENDAR/CALINIT.C lines 736 to 743 in the calendar module of WIN31-docs."
keywords: ["LoadBitmaps", "LoadBitmaps", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/loadbitmaps"
sidebar_label: "LoadBitmaps"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "LoadBitmaps function reference \u00b7 WIN31-docs", "name": "LoadBitmaps", "description": "Return TRUE iff all bitmaps loaded. Defined in WIN31/APPS/CALENDAR/CALINIT.C lines 736 to 743 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/loadbitmaps", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "LoadBitmaps", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/loadbitmaps"}]}, {"@type": "SoftwareSourceCode", "name": "LoadBitmaps", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L736-L743"}]}`}</script>
</Head>

# `LoadBitmaps`

Return TRUE iff all bitmaps loaded.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L736-L743) |
| Line range | 736–743 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `59a1006a56408870…` |
| Symbol ID | `LoadBitmaps-7ef6ce3c` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L406), lines 406–406

## Signature

```c
BOOL PASCAL LoadBitmaps(hInstance) HANDLE hInstance;
```

## Full definition

```c
BOOL PASCAL LoadBitmaps(hInstance)
    HANDLE  hInstance;
    {
    vhbmBell = LoadBitmap (hInstance, MAKEINTRESOURCE(1));
    vhbmLeftArrow = LoadBitmap (NULL, MAKEINTRESOURCE (32762));
    vhbmRightArrow = LoadBitmap (NULL, MAKEINTRESOURCE (32763));
    return vhbmBell && vhbmLeftArrow && vhbmRightArrow;
    }
```

## Description

Return TRUE iff all bitmaps loaded. If we fail to load any bitmap, DeleteBitmaps will deleted the ones already loaded. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `hInstance` | Declared as `hInstance`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `PASCAL`, `hInstance`, `hInstance`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L226) | 226 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L406) | 406 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 226
      *   If LoadBitmaps returns false, must delete those that were loaded.
      */
     if (!LoadBitmaps(hInstance))
	return CalTerminate(1);

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 406
BOOL PASCAL     AllocDr ();
BOOL PASCAL     CalTerminate(int);
BOOL PASCAL     LoadBitmaps(HANDLE);
VOID PASCAL     DeleteBitmaps(VOID);

```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [DeletePrintHandles](/functions/calendar/deleteprinthandles) (`WIN31/APPS/CALENDAR/CALINIT.C:31`)
- [CalInit](/functions/calendar/calinit) (`WIN31/APPS/CALENDAR/CALINIT.C:41`)
- [ProcessShellOptions](/functions/calendar/processshelloptions) (`WIN31/APPS/CALENDAR/CALINIT.C:653`)
- [AllocDr](/functions/calendar/allocdr) (`WIN31/APPS/CALENDAR/CALINIT.C:718`)
- [DeleteBitmaps](/functions/calendar/deletebitmaps) (`WIN31/APPS/CALENDAR/CALINIT.C:749`)
- [CalTerminate](/functions/calendar/calterminate) (`WIN31/APPS/CALENDAR/CALINIT.C:764`)
