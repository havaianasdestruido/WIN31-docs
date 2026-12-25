---
title: "FnSaveAs function reference · WIN31-docs"
description: "Function prototype (no definition in this file) defined in WIN31/APPS/CALENDAR/DECLARE.H, lines Defined in WIN31/APPS/CALENDAR/DECLARE.H lines 297 to 298 in"
keywords: ["FnSaveAs", "FnSaveAs", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fnsaveas"
sidebar_label: "FnSaveAs"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FnSaveAs function reference \u00b7 WIN31-docs", "name": "FnSaveAs", "description": "Function prototype (no definition in this file) defined in WIN31/APPS/CALENDAR/DECLARE.H, lines Defined in WIN31/APPS/CALENDAR/DECLARE.H lines 297 to 298 in", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fnsaveas", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FnSaveAs", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fnsaveas"}]}, {"@type": "SoftwareSourceCode", "name": "FnSaveAs", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L297-L298"}]}`}</script>
</Head>

# `FnSaveAs`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function prototype (no definition in this file) defined in WIN31/APPS/CALENDAR/DECLARE.H, lines 297–298.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L297-L298) |
| Line range | 297–298 |
| Module | [calendar](/modules/calendar) |
| Linkage | external (prototype, no definition in this file) |
| Kind | prototype |
| Build conditions | None detected |
| Source hash (SHA-256) | `0254d4ddb4c41dcf…` |
| Symbol ID | `FnSaveAs-da43d77a` |

## Signature

```c
/* From calcmd2.c : */ BOOL FAR PASCAL FnSaveAs (HWND, unsigned, WORD, LONG)
```

## Declaration

_External prototype: no definition was found in the documented scope._

```c
/* From calcmd2.c : */
BOOL FAR PASCAL FnSaveAs (HWND, unsigned, WORD, LONG);
```

## Description

No descriptive comment precedes this function prototype (no definition in this file) in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `HWND` | Declared in the signature as `HWND`. No further role is stated in the source comments. |
| `unsigned` | Declared in the signature as `unsigned`. No further role is stated in the source comments. |
| `WORD` | Declared in the signature as `WORD`. No further role is stated in the source comments. |
| `LONG` | Declared in the signature as `LONG`. No further role is stated in the source comments. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `FAR`, `FAR`, `PASCAL`, `PASCAL`, `FAR`, `PASCAL`, `PASCAL`, `FAR`, `FAR`, `FAR`, `FAR`, `PASCAL`, `FAR`, `FAR`, `FAR`, `FAR`, `FAR`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L298) | 298 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 298

/* From calcmd2.c : */
BOOL FAR PASCAL FnSaveAs (HWND, unsigned, WORD, LONG);
VOID PASCAL     GetRangeOfDates (HWND);
BOOL FAR PASCAL FnDate (HWND, unsigned, WORD, LONG);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

No other documented functions are defined in the same file.
