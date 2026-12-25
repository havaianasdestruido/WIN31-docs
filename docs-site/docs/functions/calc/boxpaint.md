---
title: "BoxPaint function reference · WIN31-docs"
description: "Internal near calls. Defined in WIN31/APPS/CALC/SCICALC.H lines 241 to 241 in the calc module of WIN31-docs. Signature void NEAR BoxPaint (HWND)."
keywords: ["BoxPaint", "BoxPaint", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/boxpaint"
sidebar_label: "BoxPaint"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "BoxPaint function reference \u00b7 WIN31-docs", "name": "BoxPaint", "description": "Internal near calls. Defined in WIN31/APPS/CALC/SCICALC.H lines 241 to 241 in the calc module of WIN31-docs. Signature void NEAR BoxPaint (HWND).", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/boxpaint", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "BoxPaint", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/boxpaint"}]}, {"@type": "SoftwareSourceCode", "name": "BoxPaint", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L241"}]}`}</script>
</Head>

# `BoxPaint`

Internal near calls.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L241) |
| Line range | 241–241 |
| Module | [calc](/modules/calc) |
| Linkage | external (prototype, no definition in this file) |
| Kind | prototype |
| Build conditions | None detected |
| Source hash (SHA-256) | `e69dd06baea0f3ab…` |
| Symbol ID | `BoxPaint-e2aa0631` |

## Signature

```c
void NEAR BoxPaint (HWND)
```

## Declaration

_External prototype: no definition was found in the documented scope._

```c
void   NEAR BoxPaint (HWND);
```

## Description

Internal near calls. */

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

- Behaviour summary is taken from the comment block preceding the definition in the source.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L241) | 241 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 241

/* Internal near calls.                                                   */
void   NEAR BoxPaint (HWND);    /* Config option */
void   NEAR ColorInit (DWORD);  /* Config option */
double NEAR DoOperation (short, double);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

No other documented functions are defined in the same file.
