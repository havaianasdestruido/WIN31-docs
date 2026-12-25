---
title: "anonymous@84 (KERNEL)"
description: "enum anonymous@84 declared in WIN31/CORE/KERNEL/DISASM.C, line 84. Signature, definition, callers and call sites for anonymous@84 in the documented Windows…"
keywords:
  - "anonymous@84"
  - "enum"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
slug: "/types/win31-core-kernel/anonymous-84-445796fa"
sidebar_label: "anonymous@84"
kind: "enum"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"enum anonymous@84 declared in WIN31/CORE/KERNEL/DISASM.C, line 84. Signature, definition, callers and call sites for anonymous@84 in the documented Windows\\u2026\",\"headline\":\"anonymous@84 (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"anonymous@84, enum, WIN31/CORE/KERNEL, Windows 3.1 Source\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel/anonymous-84-445796fa\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/types\",\"name\":\"Types\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel/anonymous-84-445796fa\",\"name\":\"anonymous@84\",\"position\":4}]}]"}} />
</Head>

# anonymous@84

enum anonymous@84 declared in WIN31/CORE/KERNEL/DISASM.C, line 84.

| Property | Value |
| --- | --- |
| Kind | enum |
| File | [WIN31/CORE/KERNEL/DISASM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/DISASM.C#L84) |
| Lines | 84-92 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Members detected | 0 |

## Declaration

```c


enum {				/* operand decoding classes */
	UNK,    /*NOOP,   BREG,   VREG,   SREG, */  BWI,    /*BRI,    WRI,*/
	SMOV,   IMOV,   /*IBYTE,  IWORD,  JMPW,   JMPB,   LEA,    JCond,
	GrpF,*/   Grp1,   Grp2,   Grp3,   Grp4,   Grp5,   /*IADR, */  MOVABS,
	RRM,    RRMW,   /*IMUL,*/   POPMEM, /*TEST,   ENTER,  FLOP,   ARPL,
	INOUT,  IWORD1, ASCII, */ XLAT,
};
```
## Where it is used

No function in the indexed tree mentions this name in its body.
