---
title: "mapdef (SWAPPRO)"
description: "struct mapdef declared in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 34. Signature, definition, callers and call sites for mapdef in the documented Windows 3.1…"
keywords:
  - "mapdef"
  - "struct"
  - "WIN31/CORE/KERNEL/SWAPPRO"
  - "Windows 3.1 Source"
slug: "/types/win31-core-kernel-swappro/mapdef-ffc16d53"
sidebar_label: "mapdef"
kind: "struct"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"struct mapdef declared in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 34. Signature, definition, callers and call sites for mapdef in the documented Windows 3.1\\u2026\",\"headline\":\"mapdef (SWAPPRO)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"mapdef, struct, WIN31/CORE/KERNEL/SWAPPRO, Windows 3.1 Source\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel-swappro/mapdef-ffc16d53\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/types\",\"name\":\"Types\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel-swappro\",\"name\":\"WIN31/CORE/KERNEL/SWAPPRO\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel-swappro/mapdef-ffc16d53\",\"name\":\"mapdef\",\"position\":4}]}]"}} />
</Head>

# mapdef

struct mapdef declared in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 34.

| Property | Value |
| --- | --- |
| Kind | struct |
| File | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/SWAPPRO/SWAP.C#L34) |
| Lines | 34-52 |
| Module | [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) |
| Members detected | 9 |

## Declaration

```c

/* Debug Symbol Table Structures
   -----------------------------
For each symbol table (map): (MAPDEF)
-------------------------------------------------------------------------------------------------
| map_ptr | lsa | pgm_ent | abs_cnt | abs_ptr | seg_cnt | seg_ptr | nam_max | nam_len | name... |
------------------------------------------------------------------------------------------------- */
struct  mapdef
{
	unsigned    map_ptr;    /* 16 bit ptr to next map (0 if end)    */
	unsigned    lsa    ;    /* 16 bit Load Segment address          */
	unsigned    pgm_ent;    /* 16 bit entry point segment value     */
	int         abs_cnt;    /* 16 bit count of constants in map     */
	unsigned    abs_ptr;    /* 16 bit ptr to   constant chain       */
	int         seg_cnt;    /* 16 bit count of segments in map      */
	unsigned    seg_ptr;    /* 16 bit ptr to   segment chain        */
	char        nam_max;    /*  8 bit Maximum Symbol name length    */
	char        nam_len;    /*  8 bit Symbol table name length      */
};
```
## Where it is used

- [GetSegNum](/functions/win31-core-kernel-swappro/getsegnum-8bc91b48)
- [GetSymbolString](/functions/win31-core-kernel-swappro/getsymbolstring-becf44ed)
