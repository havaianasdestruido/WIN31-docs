---
title: "nr_import (KERNEL)"
description: "struct nr_import declared in WIN31/CORE/KERNEL/NEWEXE.H, line 260. Signature, definition, callers and call sites for nr_import in the documented Windows 3.1…"
keywords:
  - "nr_import"
  - "struct"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
slug: "/types/win31-core-kernel/nr-import-d5d6f577"
sidebar_label: "nr_import"
kind: "struct"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"struct nr_import declared in WIN31/CORE/KERNEL/NEWEXE.H, line 260. Signature, definition, callers and call sites for nr_import in the documented Windows 3.1\\u2026\",\"headline\":\"nr_import (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"nr_import, struct, WIN31/CORE/KERNEL, Windows 3.1 Source\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel/nr-import-d5d6f577\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/types\",\"name\":\"Types\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel/nr-import-d5d6f577\",\"name\":\"nr_import\",\"position\":4}]}]"}} />
</Head>

# nr_import

struct nr_import declared in WIN31/CORE/KERNEL/NEWEXE.H, line 260.

| Property | Value |
| --- | --- |
| Kind | struct |
| File | [WIN31/CORE/KERNEL/NEWEXE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/NEWEXE.H#L260) |
| Lines | 260-264 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Members detected | 2 |

## Declaration

```c
        struct
          {
            unsigned short nr_mod;      /* Index into Module Reference Table */
            unsigned short nr_proc;     /* Procedure ordinal or name offset */
          }             nr_import;      /* Import */
```
## Where it is used

No function in the indexed tree mentions this name in its body.
