---
title: "tagMODSEG (SWAPPRO)"
description: "struct tagMODSEG declared in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 91. Signature, definition, callers and call sites for tagMODSEG in the documented Windows…"
keywords:
  - "tagMODSEG"
  - "struct"
  - "WIN31/CORE/KERNEL/SWAPPRO"
  - "Windows 3.1 Source"
slug: "/types/win31-core-kernel-swappro/tagmodseg-e8d6d8b7"
sidebar_label: "tagMODSEG"
kind: "struct"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"struct tagMODSEG declared in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 91. Signature, definition, callers and call sites for tagMODSEG in the documented Windows\\u2026\",\"headline\":\"tagMODSEG (SWAPPRO)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"tagMODSEG, struct, WIN31/CORE/KERNEL/SWAPPRO, Windows 3.1 Source\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel-swappro/tagmodseg-e8d6d8b7\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/types\",\"name\":\"Types\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel-swappro\",\"name\":\"WIN31/CORE/KERNEL/SWAPPRO\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel-swappro/tagmodseg-e8d6d8b7\",\"name\":\"tagMODSEG\",\"position\":4}]}]"}} />
</Head>

# tagMODSEG

struct tagMODSEG declared in WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 91.

| Property | Value |
| --- | --- |
| Kind | struct |
| File | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/SWAPPRO/SWAP.C#L91) |
| Lines | 91-102 |
| Module | [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) |
| Members detected | 2 |

## Declaration

```c

typedef struct tagMODSEG		/* Structure for saving information */
{					/* about cmd line arguments */
	int segno;	/* Special values:
			   -1	information about all segments in the module
				is supplied
			   -2	an invalid segment name was supplied, i.e.
				nothing matches this record/argument
			   >=0	valid segment number
			*/
	char szModule[32];	/* Name of module */
} MODSEG, *PMODSEG;
```
## Where it is used

No function in the indexed tree mentions this name in its body.
