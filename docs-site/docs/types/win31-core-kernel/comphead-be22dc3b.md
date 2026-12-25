---
title: "COMPHEAD (KERNEL)"
description: "struct COMPHEAD declared in WIN31/CORE/KERNEL/LZEXP.C, line 40. Signature, definition, callers and call sites for COMPHEAD in the documented Windows 3.1…"
keywords:
  - "COMPHEAD"
  - "struct"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
slug: "/types/win31-core-kernel/comphead-be22dc3b"
sidebar_label: "COMPHEAD"
kind: "struct"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"struct COMPHEAD declared in WIN31/CORE/KERNEL/LZEXP.C, line 40. Signature, definition, callers and call sites for COMPHEAD in the documented Windows 3.1\\u2026\",\"headline\":\"COMPHEAD (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"COMPHEAD, struct, WIN31/CORE/KERNEL, Windows 3.1 Source\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel/comphead-be22dc3b\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/types\",\"name\":\"Types\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel/comphead-be22dc3b\",\"name\":\"COMPHEAD\",\"position\":4}]}]"}} />
</Head>

# COMPHEAD

struct COMPHEAD declared in WIN31/CORE/KERNEL/LZEXP.C, line 40.

| Property | Value |
| --- | --- |
| Kind | struct |
| File | [WIN31/CORE/KERNEL/LZEXP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LZEXP.C#L40) |
| Lines | 40-45 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Members detected | 3 |

## Declaration

```c

struct COMPHEAD {		    // Compressed segment/resource header
    BYTE  Sig;				// signature
    BYTE  Method;			// compression method
    DWORD cbSize;			// # compressed bytes following
};
```
## Where it is used

- [LZDecode](/functions/win31-core-kernel/lzdecode-32fa09a7)
