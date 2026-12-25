---
title: "FARADDR (KERNEL)"
description: "struct FARADDR declared in WIN31/CORE/KERNEL/KERNEL.H, line 59. Signature, definition, callers and call sites for FARADDR in the documented Windows 3.1 source…"
keywords:
  - "FARADDR"
  - "struct"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
slug: "/types/win31-core-kernel/faraddr-6cb407cd"
sidebar_label: "FARADDR"
kind: "struct"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"struct FARADDR declared in WIN31/CORE/KERNEL/KERNEL.H, line 59. Signature, definition, callers and call sites for FARADDR in the documented Windows 3.1 source\\u2026\",\"headline\":\"FARADDR (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"FARADDR, struct, WIN31/CORE/KERNEL, Windows 3.1 Source\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel/faraddr-6cb407cd\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/types\",\"name\":\"Types\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel/faraddr-6cb407cd\",\"name\":\"FARADDR\",\"position\":4}]}]"}} />
</Head>

# FARADDR

struct FARADDR declared in WIN31/CORE/KERNEL/KERNEL.H, line 59.

| Property | Value |
| --- | --- |
| Kind | struct |
| File | [WIN31/CORE/KERNEL/KERNEL.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/KERNEL.H#L59) |
| Lines | 59-63 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Members detected | 2 |

## Declaration

```c

typedef struct {
    WORD Offset;
    WORD Segment;
    } FARADDR;
```
## Where it is used

No function in the indexed tree mentions this name in its body.
