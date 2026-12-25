---
title: "ColorInit function reference · WIN31-docs"
description: "Config option */ Defined in WIN31/APPS/CALC/SCICALC.H lines 242 to 242 in the calc module of WIN31-docs. Signature void NEAR ColorInit (DWORD)."
keywords: ["ColorInit", "ColorInit", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/colorinit"
sidebar_label: "ColorInit"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "ColorInit function reference \u00b7 WIN31-docs", "name": "ColorInit", "description": "Config option */ Defined in WIN31/APPS/CALC/SCICALC.H lines 242 to 242 in the calc module of WIN31-docs. Signature void NEAR ColorInit (DWORD).", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/colorinit", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "ColorInit", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/colorinit"}]}, {"@type": "SoftwareSourceCode", "name": "ColorInit", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L242"}]}`}</script>
</Head>

# `ColorInit`

Config option */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L242) |
| Line range | 242–242 |
| Module | [calc](/modules/calc) |
| Linkage | external (prototype, no definition in this file) |
| Kind | prototype |
| Build conditions | None detected |
| Source hash (SHA-256) | `97fc49848354a393…` |
| Symbol ID | `ColorInit-21a6446e` |

## Signature

```c
void NEAR ColorInit (DWORD)
```

## Declaration

_External prototype: no definition was found in the documented scope._

```c
void   NEAR ColorInit (DWORD);
```

## Description

Config option */

### Parameters

| Parameter | Notes |
| --- | --- |
| `DWORD` | Unnamed parameter declared as `DWORD`. |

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

- Behaviour summary is taken from the comment block preceding the definition in the source.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L242) | 242 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 242
/* Internal near calls.                                                   */
void   NEAR BoxPaint (HWND);    /* Config option */
void   NEAR ColorInit (DWORD);  /* Config option */
double NEAR DoOperation (short, double);
void   NEAR DrawTheStupidThing(void);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

No other documented functions are defined in the same file.
