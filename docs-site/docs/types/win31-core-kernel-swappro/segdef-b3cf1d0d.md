---
title: "segdef (SWAPPRO)"
description: "struct segdef declared in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 60. Signature, definition, callers and call sites for segdef in the documented Windows 3.1…"
keywords:
  - "segdef"
  - "struct"
  - "WIN31/CORE/KERNEL/SWAPPRO"
  - "Windows 3.1 Source"
slug: "/types/win31-core-kernel-swappro/segdef-b3cf1d0d"
sidebar_label: "segdef"
kind: "struct"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"struct segdef declared in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 60. Signature, definition, callers and call sites for segdef in the documented Windows 3.1\\u2026\",\"headline\":\"segdef (SWAPPRO)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"segdef, struct, WIN31/CORE/KERNEL/SWAPPRO, Windows 3.1 Source\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel-swappro/segdef-b3cf1d0d\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/types\",\"name\":\"Types\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel-swappro\",\"name\":\"WIN31/CORE/KERNEL/SWAPPRO\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel-swappro/segdef-b3cf1d0d\",\"name\":\"segdef\",\"position\":4}]}]"}} />
</Head>

# segdef

struct segdef declared in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 60.

| Property | Value |
| --- | --- |
| Kind | struct |
| File | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/SWAPPRO/SWAP.C#L60) |
| Lines | 60-79 |
| Module | [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) |
| Members detected | 12 |

## Declaration

```c

/* For each segment/group within a symbol table: (SEGDEF)
--------------------------------------------------------------
| nxt_seg | sym_cnt | sym_ptr | seg_lsa | name_len | name... |
-------------------------------------------------------------- */
struct  segdef
{
	unsigned    nxt_seg;    /* 16 bit ptr to next segment(0 if end) */
	int         sym_cnt;    /* 16 bit count of symbols in sym list  */
	unsigned    sym_ptr;    /* 16 bit ptr to symbol list            */
	unsigned    seg_lsa;    /* 16 bit Load Segment address          */
	unsigned    seg_in0;    /* 16 bit instance 0 physical address   */
	unsigned    seg_in1;    /* 16 bit instance 1 physical address   */
	unsigned    seg_in2;    /* 16 bit instance 2 physical address   */
	unsigned    seg_in3;    /* 16 bit instance 3 physical address   */
	unsigned    seg_lin;    /* 16 bit ptr to line number record     */
	char        seg_ldd;    /*  8 bit boolean 0 if seg not loaded   */
	char        seg_cin;    /*  8 bit current instance              */
	char        nam_len;    /*  8 bit Segment name length           */
};
```
## Where it is used

- [GetSegNum](/functions/win31-core-kernel-swappro/getsegnum-8bc91b48)
- [GetSymbolString](/functions/win31-core-kernel-swappro/getsymbolstring-becf44ed)
