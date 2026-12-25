---
title: "OutputDebugString function reference · WIN31-docs"
description: "Function prototype (no definition in this file) defined in WIN31/APPS/CALC/SCICALC.H, lines 264–264. Defined in WIN31/APPS/CALC/SCICALC.H lines 264 to 264 in"
keywords: ["OutputDebugString", "OutputDebugString", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/outputdebugstring"
sidebar_label: "OutputDebugString"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "OutputDebugString function reference \u00b7 WIN31-docs", "name": "OutputDebugString", "description": "Function prototype (no definition in this file) defined in WIN31/APPS/CALC/SCICALC.H, lines 264\u2013264. Defined in WIN31/APPS/CALC/SCICALC.H lines 264 to 264 in", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/outputdebugstring", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "OutputDebugString", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/outputdebugstring"}]}, {"@type": "SoftwareSourceCode", "name": "OutputDebugString", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L264"}]}`}</script>
</Head>

# `OutputDebugString`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function prototype (no definition in this file) defined in WIN31/APPS/CALC/SCICALC.H, lines 264–264.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L264) |
| Line range | 264–264 |
| Module | [calc](/modules/calc) |
| Linkage | external (prototype, no definition in this file) |
| Kind | prototype |
| Build conditions | #if 0 |
| Source hash (SHA-256) | `cc35cd50fcb887ee…` |
| Symbol ID | `OutputDebugString-20645ebf` |

## Signature

```c
PASCAL OutputDebugString(LPSTR)
```

## Declaration

_External prototype: no definition was found in the documented scope._

```c
PASCAL OutputDebugString(LPSTR);
```

## Description

No descriptive comment precedes this function prototype (no definition in this file) in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `LPSTR` | Unnamed parameter declared as `LPSTR`. |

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
- Build conditions enclosing this definition: #if 0.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L264) | 264 | call | confirmed |
| InitForms | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L42) | 42 | call | confirmed |
| InitForms | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L52) | 52 | call | confirmed |
| InitForms | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L62) | 62 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 264
int   FAR PASCAL lstrcmp (LPSTR, LPSTR) ;

void   FAR PASCAL OutputDebugString(LPSTR);
#endif

```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 42

#ifdef DEBUG
         OutputDebugString ("SCICALC: InitForms: FindResource failed.");
#endif

```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 52

#ifdef DEBUG
         OutputDebugString ("SCICALC: InitForms: LoadResource failed.");
#endif

```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 62

#ifdef DEBUG
         OutputDebugString ("SCICALC: InitForms: LockResource failed.");
#endif

```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

No other documented functions are defined in the same file.
