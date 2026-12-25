---
title: "DOPARAMS (KERNEL)"
description: "struct DOPARAMS declared in WIN31/CORE/KERNEL/ERROR.C, line 115. Signature, definition, callers and call sites for DOPARAMS in the documented Windows 3.1…"
keywords:
  - "DOPARAMS"
  - "struct"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
slug: "/types/win31-core-kernel/doparams-af94e48b"
sidebar_label: "DOPARAMS"
kind: "struct"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"struct DOPARAMS declared in WIN31/CORE/KERNEL/ERROR.C, line 115. Signature, definition, callers and call sites for DOPARAMS in the documented Windows 3.1\\u2026\",\"headline\":\"DOPARAMS (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"DOPARAMS, struct, WIN31/CORE/KERNEL, Windows 3.1 Source\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel/doparams-af94e48b\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/types\",\"name\":\"Types\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel/doparams-af94e48b\",\"name\":\"DOPARAMS\",\"position\":4}]}]"}} />
</Head>

# DOPARAMS

struct DOPARAMS declared in WIN31/CORE/KERNEL/ERROR.C, line 115.

| Property | Value |
| --- | --- |
| Kind | struct |
| File | [WIN31/CORE/KERNEL/ERROR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/ERROR.C#L115) |
| Lines | 115-121 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Members detected | 3 |

## Declaration

```c

typedef struct
{
    UINT flags;
    LPCSTR lpszFmt;
    WORD args[1];
} DOPARAMS;
```
## Where it is used

- [DebugOutput2](/functions/win31-core-kernel/debugoutput2-1894a50f)
