---
title: "mapend (SWAPPRO)"
description: "struct mapend declared in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 53. Signature, definition, callers and call sites for mapend in the documented Windows 3.1…"
keywords:
  - "mapend"
  - "struct"
  - "WIN31/CORE/KERNEL/SWAPPRO"
  - "Windows 3.1 Source"
slug: "/types/win31-core-kernel-swappro/mapend-7c58d498"
sidebar_label: "mapend"
kind: "struct"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"struct mapend declared in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 53. Signature, definition, callers and call sites for mapend in the documented Windows 3.1\\u2026\",\"headline\":\"mapend (SWAPPRO)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"mapend, struct, WIN31/CORE/KERNEL/SWAPPRO, Windows 3.1 Source\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel-swappro/mapend-7c58d498\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/types\",\"name\":\"Types\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel-swappro\",\"name\":\"WIN31/CORE/KERNEL/SWAPPRO\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel-swappro/mapend-7c58d498\",\"name\":\"mapend\",\"position\":4}]}]"}} />
</Head>

# mapend

struct mapend declared in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 53.

| Property | Value |
| --- | --- |
| Kind | struct |
| File | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/SWAPPRO/SWAP.C#L53) |
| Lines | 53-59 |
| Module | [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) |
| Members detected | 3 |

## Declaration

```c

struct  mapend
{
	unsigned        chnend;         /* end of map chain (0) */
	char            rel;            /* release              */
	char            ver;            /* version              */
};
```
## Where it is used

- [GetSegNum](/functions/win31-core-kernel-swappro/getsegnum-8bc91b48)
- [GetSymbolString](/functions/win31-core-kernel-swappro/getsymbolstring-becf44ed)
