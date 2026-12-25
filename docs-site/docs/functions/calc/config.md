---
title: "Config function reference · WIN31-docs"
description: "Function prototype (no definition in this file) defined in WIN31/APPS/CALC/SCICALC.H, lines 226–226. Defined in WIN31/APPS/CALC/SCICALC.H lines 226 to 226 in"
keywords: ["Config", "Config", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/config"
sidebar_label: "Config"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "Config function reference \u00b7 WIN31-docs", "name": "Config", "description": "Function prototype (no definition in this file) defined in WIN31/APPS/CALC/SCICALC.H, lines 226\u2013226. Defined in WIN31/APPS/CALC/SCICALC.H lines 226 to 226 in", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/config", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "Config", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/config"}]}, {"@type": "SoftwareSourceCode", "name": "Config", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L226"}]}`}</script>
</Head>

# `Config`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function prototype (no definition in this file) defined in WIN31/APPS/CALC/SCICALC.H, lines 226–226.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L226) |
| Line range | 226–226 |
| Module | [calc](/modules/calc) |
| Linkage | external (prototype, no definition in this file) |
| Kind | prototype |
| Build conditions | None detected |
| Source hash (SHA-256) | `0be5d2644008e657…` |
| Symbol ID | `Config-d6d80982` |

## Signature

```c
PASCAL Config (HWND, unsigned, WORD, LONG)
```

## Declaration

_External prototype: no definition was found in the documented scope._

```c
PASCAL Config (HWND, unsigned, WORD, LONG);
```

## Description

No descriptive comment precedes this function prototype (no definition in this file) in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `HWND` | Unnamed parameter declared as `HWND`. |
| `LONG` | Unnamed parameter declared as `LONG`. |
| `WORD` | Unnamed parameter declared as `WORD`. |
| `unsigned` | Unnamed parameter declared as `unsigned`. |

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
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L226) | 226 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 226
/* Exports.                                                               */
long   FAR PASCAL CalcWndProc (HWND, unsigned, WORD, LONG);
BOOL   FAR PASCAL Config (HWND, unsigned, WORD, LONG); /* Config option */
BOOL   FAR PASCAL StatBoxProc (HWND, unsigned, WORD, LONG);

```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

No other documented functions are defined in the same file.
