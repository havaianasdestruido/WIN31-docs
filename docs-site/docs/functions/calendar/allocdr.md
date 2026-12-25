---
title: "AllocDr function reference · WIN31-docs"
description: "AllocDr ****/ Defined in WIN31/APPS/CALENDAR/CALINIT.C lines 718 to 729 in the calendar module of WIN31-docs. Signature BOOL PASCAL AllocDr ()."
keywords: ["AllocDr", "AllocDr", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/allocdr"
sidebar_label: "AllocDr"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "AllocDr function reference \u00b7 WIN31-docs", "name": "AllocDr", "description": "AllocDr ****/ Defined in WIN31/APPS/CALENDAR/CALINIT.C lines 718 to 729 in the calendar module of WIN31-docs. Signature BOOL PASCAL AllocDr ().", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/allocdr", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "AllocDr", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/allocdr"}]}, {"@type": "SoftwareSourceCode", "name": "AllocDr", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L718-L729"}]}`}</script>
</Head>

# `AllocDr`

AllocDr ****/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L718-L729) |
| Line range | 718–729 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `74da87ef59ea9639…` |
| Symbol ID | `AllocDr-5530f328` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L404), lines 404–404

## Signature

```c
BOOL PASCAL AllocDr ()
```

## Full definition

```c
BOOL PASCAL AllocDr ()
     {
     register int i;

     for (i=0; i < CDR; i++)
	  {
	  /* Note - the DRs get marked free by New. */
	  if (!(vrghlmDr [i] = LocalAlloc (LMEM_MOVEABLE | LMEM_ZEROINIT, CBDRMAX)))
		return FALSE;
	  }
	  return TRUE;
     }
```

## Description

AllocDr ****/

### Parameters

This function declares no parameters.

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `PASCAL`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L142) | 142 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L404) | 404 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 142

     /* Allocate the DRs. */
     if (!AllocDr ())
	return FALSE;

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 404
/* From calinit.c : */
BOOL PASCAL far CalInit (HANDLE, HANDLE, LPSTR, int);
BOOL PASCAL     AllocDr ();
BOOL PASCAL     CalTerminate(int);
BOOL PASCAL     LoadBitmaps(HANDLE);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [DeletePrintHandles](/functions/calendar/deleteprinthandles) (`WIN31/APPS/CALENDAR/CALINIT.C:31`)
- [CalInit](/functions/calendar/calinit) (`WIN31/APPS/CALENDAR/CALINIT.C:41`)
- [ProcessShellOptions](/functions/calendar/processshelloptions) (`WIN31/APPS/CALENDAR/CALINIT.C:653`)
- [LoadBitmaps](/functions/calendar/loadbitmaps) (`WIN31/APPS/CALENDAR/CALINIT.C:736`)
- [DeleteBitmaps](/functions/calendar/deletebitmaps) (`WIN31/APPS/CALENDAR/CALINIT.C:749`)
- [CalTerminate](/functions/calendar/calterminate) (`WIN31/APPS/CALENDAR/CALINIT.C:764`)
