---
title: "rsrc_typeinfo (KERNEL)"
description: "struct rsrc_typeinfo declared in WIN31/CORE/KERNEL/NEWEXE.H, line 309. Signature, definition, callers and call sites for rsrc_typeinfo in the documented…"
keywords:
  - "rsrc_typeinfo"
  - "struct"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
slug: "/types/win31-core-kernel/rsrc-typeinfo-4583faef"
sidebar_label: "rsrc_typeinfo"
kind: "struct"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"struct rsrc_typeinfo declared in WIN31/CORE/KERNEL/NEWEXE.H, line 309. Signature, definition, callers and call sites for rsrc_typeinfo in the documented\\u2026\",\"headline\":\"rsrc_typeinfo (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"rsrc_typeinfo, struct, WIN31/CORE/KERNEL, Windows 3.1 Source\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel/rsrc-typeinfo-4583faef\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/types\",\"name\":\"Types\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel/rsrc-typeinfo-4583faef\",\"name\":\"rsrc_typeinfo\",\"position\":4}]}]"}} />
</Head>

# rsrc_typeinfo

struct rsrc_typeinfo declared in WIN31/CORE/KERNEL/NEWEXE.H, line 309.

| Property | Value |
| --- | --- |
| Kind | struct |
| File | [WIN31/CORE/KERNEL/NEWEXE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/NEWEXE.H#L309) |
| Lines | 309-319 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Members detected | 3 |

## Declaration

```c

#define RS_LEN( x )    (x).rs_len
#define RS_STRING( x ) (x).rs_string

/* Resource type information block */
struct rsrc_typeinfo
    {
    unsigned short rt_id;
    unsigned short rt_nres;
    long rt_proc;
    };
```
## Where it is used

- [LoadExeHeader](/functions/win31-core-kernel/loadexeheader-78b75471)
- [ILoadResource](/functions/win31-core-kernel/iloadresource-ee079cf4)
- [ISetResourceHandler](/functions/win31-core-kernel/isetresourcehandler-07043e9f)
- [IFindResource](/functions/win31-core-kernel/ifindresource-88ab5a07)
- [PreloadResources](/functions/win31-core-kernel/preloadresources-49b32d66)
