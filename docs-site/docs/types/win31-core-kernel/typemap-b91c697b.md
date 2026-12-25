---
title: "TYPEMAP (KERNEL)"
description: "struct TYPEMAP declared in WIN31/CORE/KERNEL/ERROR.C, line 29. Signature, definition, callers and call sites for TYPEMAP in the documented Windows 3.1 source…"
keywords:
  - "TYPEMAP"
  - "struct"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
slug: "/types/win31-core-kernel/typemap-b91c697b"
sidebar_label: "TYPEMAP"
kind: "struct"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"struct TYPEMAP declared in WIN31/CORE/KERNEL/ERROR.C, line 29. Signature, definition, callers and call sites for TYPEMAP in the documented Windows 3.1 source\\u2026\",\"headline\":\"TYPEMAP (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"TYPEMAP, struct, WIN31/CORE/KERNEL, Windows 3.1 Source\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel/typemap-b91c697b\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/types\",\"name\":\"Types\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel/typemap-b91c697b\",\"name\":\"TYPEMAP\",\"position\":4}]}]"}} />
</Head>

# TYPEMAP

struct TYPEMAP declared in WIN31/CORE/KERNEL/ERROR.C, line 29.

| Property | Value |
| --- | --- |
| Kind | struct |
| File | [WIN31/CORE/KERNEL/ERROR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/ERROR.C#L29) |
| Lines | 29-39 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Members detected | 3 |

## Declaration

```c

#define FMT_WORD    0
#define FMT_DWORD   1
#define FMT_LP      2

struct TYPEMAP
{
    UINT err;
    char* szType;       // Compiler bug: this can't be _based
    char CODESEG* szFmt;
};
```
## Where it is used

- [LogParamError2](/functions/win31-core-kernel/logparamerror2-4e6a495f)
