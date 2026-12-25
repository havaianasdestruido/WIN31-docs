---
title: "DeletePrintHandles function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALINIT.C, lines 31–38. Defined in WIN31/APPS/CALENDAR/CALINIT.C lines 31 to 38 in the calendar module of WIN31-docs."
keywords: ["DeletePrintHandles", "DeletePrintHandles", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/deleteprinthandles"
sidebar_label: "DeletePrintHandles"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "DeletePrintHandles function reference \u00b7 WIN31-docs", "name": "DeletePrintHandles", "description": "Function defined in WIN31/APPS/CALENDAR/CALINIT.C, lines 31\u201338. Defined in WIN31/APPS/CALENDAR/CALINIT.C lines 31 to 38 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/deleteprinthandles", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "DeletePrintHandles", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/deleteprinthandles"}]}, {"@type": "SoftwareSourceCode", "name": "DeletePrintHandles", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L31-L38"}]}`}</script>
</Head>

# `DeletePrintHandles`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALINIT.C, lines 31–38.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L31-L38) |
| Line range | 31–38 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `e15ae90d5d9c5ed6…` |
| Symbol ID | `DeletePrintHandles-f757dbb7` |

## Signature

```c
void NEAR PASCAL DeletePrintHandles()
```

## Full definition

```c
void NEAR PASCAL DeletePrintHandles()
{
	if(vPD.hDevNames)
		GlobalFree(vPD.hDevNames);
	if(vPD.hDevMode)
		GlobalFree(vPD.hDevMode);
	vPD.hDevMode = vPD.hDevNames = NULL;
}
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

This function declares no parameters.

### Returns

Returns a value of the declared type `void NEAR PASCAL`.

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `NEAR`, `PASCAL`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalTerminate | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L772) | 772 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 772
	case 2:
            DeleteDC (vhDCMemory);
	    DeletePrintHandles(); /* Added for PrintDlg Setup. */
	case 1:
            DeleteBitmaps();
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [CalInit](/functions/calendar/calinit) (`WIN31/APPS/CALENDAR/CALINIT.C:41`)
- [ProcessShellOptions](/functions/calendar/processshelloptions) (`WIN31/APPS/CALENDAR/CALINIT.C:653`)
- [AllocDr](/functions/calendar/allocdr) (`WIN31/APPS/CALENDAR/CALINIT.C:718`)
- [LoadBitmaps](/functions/calendar/loadbitmaps) (`WIN31/APPS/CALENDAR/CALINIT.C:736`)
- [DeleteBitmaps](/functions/calendar/deletebitmaps) (`WIN31/APPS/CALENDAR/CALINIT.C:749`)
- [CalTerminate](/functions/calendar/calterminate) (`WIN31/APPS/CALENDAR/CALINIT.C:764`)
