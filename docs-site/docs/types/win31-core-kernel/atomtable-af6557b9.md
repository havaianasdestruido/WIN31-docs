---
title: "ATOMTABLE (KERNEL)"
description: "struct ATOMTABLE declared in WIN31/CORE/KERNEL/KERNEL.H, line 313. Signature, definition, callers and call sites for ATOMTABLE in the documented Windows 3.1…"
keywords:
  - "ATOMTABLE"
  - "struct"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
slug: "/types/win31-core-kernel/atomtable-af6557b9"
sidebar_label: "ATOMTABLE"
kind: "struct"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"struct ATOMTABLE declared in WIN31/CORE/KERNEL/KERNEL.H, line 313. Signature, definition, callers and call sites for ATOMTABLE in the documented Windows 3.1\\u2026\",\"headline\":\"ATOMTABLE (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"ATOMTABLE, struct, WIN31/CORE/KERNEL, Windows 3.1 Source\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel/atomtable-af6557b9\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/types\",\"name\":\"Types\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel/atomtable-af6557b9\",\"name\":\"ATOMTABLE\",\"position\":4}]}]"}} />
</Head>

# ATOMTABLE

struct ATOMTABLE declared in WIN31/CORE/KERNEL/KERNEL.H, line 313.

| Property | Value |
| --- | --- |
| Kind | struct |
| File | [WIN31/CORE/KERNEL/KERNEL.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/KERNEL.H#L313) |
| Lines | 313-317 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Members detected | 2 |

## Declaration

```c

typedef struct {
    int     numEntries;
    PATOM   pAtom[ 1 ];
} ATOMTABLE;
```
## Where it is used

No function in the indexed tree mentions this name in its body.
