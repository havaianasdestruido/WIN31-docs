---
title: "DeleteBitmaps function reference · WIN31-docs"
description: "Delete bitmaps that have been loaded. Defined in WIN31/APPS/CALENDAR/CALINIT.C lines 749 to 759 in the calendar module of WIN31-docs."
keywords: ["DeleteBitmaps", "DeleteBitmaps", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/deletebitmaps"
sidebar_label: "DeleteBitmaps"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "DeleteBitmaps function reference \u00b7 WIN31-docs", "name": "DeleteBitmaps", "description": "Delete bitmaps that have been loaded. Defined in WIN31/APPS/CALENDAR/CALINIT.C lines 749 to 759 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/deletebitmaps", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "DeleteBitmaps", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/deletebitmaps"}]}, {"@type": "SoftwareSourceCode", "name": "DeleteBitmaps", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L749-L759"}]}`}</script>
</Head>

# `DeleteBitmaps`

Delete bitmaps that have been loaded.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L749-L759) |
| Line range | 749–759 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `fafe97db54c1965c…` |
| Symbol ID | `DeleteBitmaps-8f419e4d` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L407), lines 407–407

## Signature

```c
VOID PASCAL DeleteBitmaps()
```

## Full definition

```c
VOID PASCAL DeleteBitmaps()
    {
    if (vhbmBell)
        DeleteObject(vhbmBell);

    if (vhbmLeftArrow)
        DeleteObject(vhbmLeftArrow);

    if (vhbmRightArrow)
	DeleteObject(vhbmRightArrow);
    }
```

## Description

Delete bitmaps that have been loaded. Depends on handles having been initialized to 0. */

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `PASCAL`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalTerminate | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L774) | 774 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L407) | 407 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 774
	    DeletePrintHandles(); /* Added for PrintDlg Setup. */
	case 1:
            DeleteBitmaps();

	case 0:
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 407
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
- [LoadBitmaps](/functions/calendar/loadbitmaps) (`WIN31/APPS/CALENDAR/CALINIT.C:736`)
- [CalTerminate](/functions/calendar/calterminate) (`WIN31/APPS/CALENDAR/CALINIT.C:764`)
