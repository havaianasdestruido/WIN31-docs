---
title: "symdef (SWAPPRO)"
description: "struct symdef declared in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 80. Signature, definition, callers and call sites for symdef in the documented Windows 3.1…"
keywords:
  - "symdef"
  - "struct"
  - "WIN31/CORE/KERNEL/SWAPPRO"
  - "Windows 3.1 Source"
slug: "/types/win31-core-kernel-swappro/symdef-69a6806d"
sidebar_label: "symdef"
kind: "struct"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"struct symdef declared in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 80. Signature, definition, callers and call sites for symdef in the documented Windows 3.1\\u2026\",\"headline\":\"symdef (SWAPPRO)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"symdef, struct, WIN31/CORE/KERNEL/SWAPPRO, Windows 3.1 Source\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel-swappro/symdef-69a6806d\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/types\",\"name\":\"Types\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel-swappro\",\"name\":\"WIN31/CORE/KERNEL/SWAPPRO\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel-swappro/symdef-69a6806d\",\"name\":\"symdef\",\"position\":4}]}]"}} />
</Head>

# symdef

struct symdef declared in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 80.

| Property | Value |
| --- | --- |
| Kind | struct |
| File | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/SWAPPRO/SWAP.C#L80) |
| Lines | 80-90 |
| Module | [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) |
| Members detected | 2 |

## Declaration

```c

/*  Followed by a list of SYMDEF's..
    for each symbol within a segment/group: (SYMDEF)
-------------------------------
| sym_val | nam_len | name... |
------------------------------- */
struct  symdef
{
	unsigned    sym_val;    /* 16 bit symbol addr or const          */
	char        nam_len;    /*  8 bit symbol name length            */
};
```
## Where it is used

- [GetSymbolString](/functions/win31-core-kernel-swappro/getsymbolstring-becf44ed)
