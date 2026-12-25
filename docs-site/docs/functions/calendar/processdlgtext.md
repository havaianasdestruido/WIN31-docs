---
title: "ProcessDlgText function reference · WIN31-docs"
description: "Function prototype (no definition in this file) defined in WIN31/APPS/CALENDAR/DECLARE.H, lines Defined in WIN31/APPS/CALENDAR/DECLARE.H lines 304 to 304 in"
keywords: ["ProcessDlgText", "ProcessDlgText", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/processdlgtext"
sidebar_label: "ProcessDlgText"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "ProcessDlgText function reference \u00b7 WIN31-docs", "name": "ProcessDlgText", "description": "Function prototype (no definition in this file) defined in WIN31/APPS/CALENDAR/DECLARE.H, lines Defined in WIN31/APPS/CALENDAR/DECLARE.H lines 304 to 304 in", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/processdlgtext", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "ProcessDlgText", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/processdlgtext"}]}, {"@type": "SoftwareSourceCode", "name": "ProcessDlgText", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L304"}]}`}</script>
</Head>

# `ProcessDlgText`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function prototype (no definition in this file) defined in WIN31/APPS/CALENDAR/DECLARE.H, lines 304–304.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L304) |
| Line range | 304–304 |
| Module | [calendar](/modules/calendar) |
| Linkage | external (prototype, no definition in this file) |
| Kind | prototype |
| Build conditions | None detected |
| Source hash (SHA-256) | `4f34b0f207dc2f73…` |
| Symbol ID | `ProcessDlgText-901838ff` |

## Signature

```c
BOOL PASCAL ProcessDlgText(BOOL)
```

## Declaration

_External prototype: no definition was found in the documented scope._

```c
BOOL PASCAL     ProcessDlgText(BOOL);
```

## Description

No descriptive comment precedes this function prototype (no definition in this file) in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `BOOL` | Declared in the signature as `BOOL`. No further role is stated in the source comments. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`, `PASCAL`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L304) | 304 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 304
BOOL FAR PASCAL FnSpecialTime (HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL FnPageSetup (HWND, unsigned, WORD, LONG);
BOOL PASCAL     ProcessDlgText(BOOL);
int  PASCAL     ChangeToPM ( TM *);
BOOL FAR PASCAL FnDaySettings (HWND, unsigned, WORD, LONG);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

No other documented functions are defined in the same file.
