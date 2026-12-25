---
title: "Int2Ascii function reference · WIN31-docs"
description: "Function prototype (no definition in this file) defined in WIN31/APPS/CALENDAR/DECLARE.H, lines Defined in WIN31/APPS/CALENDAR/DECLARE.H lines 444 to 444 in"
keywords: ["Int2Ascii", "Int2Ascii", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/int2ascii"
sidebar_label: "Int2Ascii"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "Int2Ascii function reference \u00b7 WIN31-docs", "name": "Int2Ascii", "description": "Function prototype (no definition in this file) defined in WIN31/APPS/CALENDAR/DECLARE.H, lines Defined in WIN31/APPS/CALENDAR/DECLARE.H lines 444 to 444 in", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/int2ascii", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "Int2Ascii", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/int2ascii"}]}, {"@type": "SoftwareSourceCode", "name": "Int2Ascii", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L444"}]}`}</script>
</Head>

# `Int2Ascii`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function prototype (no definition in this file) defined in WIN31/APPS/CALENDAR/DECLARE.H, lines 444–444.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L444) |
| Line range | 444–444 |
| Module | [calendar](/modules/calendar) |
| Linkage | external (prototype, no definition in this file) |
| Kind | prototype |
| Build conditions | None detected |
| Source hash (SHA-256) | `035ceb8a183d9067…` |
| Symbol ID | `Int2Ascii-f745c80e` |

## Signature

```c
far Int2Ascii (int, char *, BOOL)
```

## Declaration

_External prototype: no definition was found in the documented scope._

```c
far Int2Ascii (int, char *, BOOL);
```

## Description

No descriptive comment precedes this function prototype (no definition in this file) in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `BOOL` | Unnamed parameter declared as `BOOL`. |
| `char` | Unnamed parameter declared as `char`. |
| `int` | Unnamed parameter declared as `int`. |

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
- Global(s) declared for this file referenced by name in the body: `far`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L444) | 444 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 444
VOID PASCAL   far DlgInitSaveAs(HWND, int, int, int, POFSTRUCT);
char * PASCAL far PFileInPath(char *);
char * PASCAL far Int2Ascii (int, char *, BOOL);

```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

No other documented functions are defined in the same file.
