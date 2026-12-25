---
title: "tagRIPINFO (KERNEL)"
description: "struct tagRIPINFO declared in WIN31/CORE/KERNEL/RIP.C, line 117. Signature, definition, callers and call sites for tagRIPINFO in the documented Windows 3.1…"
keywords:
  - "tagRIPINFO"
  - "struct"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
slug: "/types/win31-core-kernel/tagripinfo-3ee639ab"
sidebar_label: "tagRIPINFO"
kind: "struct"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"struct tagRIPINFO declared in WIN31/CORE/KERNEL/RIP.C, line 117. Signature, definition, callers and call sites for tagRIPINFO in the documented Windows 3.1\\u2026\",\"headline\":\"tagRIPINFO (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"tagRIPINFO, struct, WIN31/CORE/KERNEL, Windows 3.1 Source\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel/tagripinfo-3ee639ab\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/types\",\"name\":\"Types\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel/tagripinfo-3ee639ab\",\"name\":\"tagRIPINFO\",\"position\":4}]}]"}} />
</Head>

# tagRIPINFO

struct tagRIPINFO declared in WIN31/CORE/KERNEL/RIP.C, line 117.

| Property | Value |
| --- | --- |
| Kind | struct |
| File | [WIN31/CORE/KERNEL/RIP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/RIP.C#L117) |
| Lines | 117-125 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Members detected | 4 |

## Declaration

```c


typedef struct tagRIPINFO
{
	char	  symName[128];
	LPSTR	  pSymName;
	DWORD	  symFPos;
	int 	  symFH;
}
```
## Where it is used

No function in the indexed tree mentions this name in its body.
