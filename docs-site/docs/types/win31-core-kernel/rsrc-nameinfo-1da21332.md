---
title: "rsrc_nameinfo (KERNEL)"
description: "struct rsrc_nameinfo declared in WIN31/CORE/KERNEL/NEWEXE.H, line 320. Signature, definition, callers and call sites for rsrc_nameinfo in the documented…"
keywords:
  - "rsrc_nameinfo"
  - "struct"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
slug: "/types/win31-core-kernel/rsrc-nameinfo-1da21332"
sidebar_label: "rsrc_nameinfo"
kind: "struct"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"struct rsrc_nameinfo declared in WIN31/CORE/KERNEL/NEWEXE.H, line 320. Signature, definition, callers and call sites for rsrc_nameinfo in the documented\\u2026\",\"headline\":\"rsrc_nameinfo (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"rsrc_nameinfo, struct, WIN31/CORE/KERNEL, Windows 3.1 Source\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel/rsrc-nameinfo-1da21332\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/types\",\"name\":\"Types\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel/rsrc-nameinfo-1da21332\",\"name\":\"rsrc_nameinfo\",\"position\":4}]}]"}} />
</Head>

# rsrc_nameinfo

struct rsrc_nameinfo declared in WIN31/CORE/KERNEL/NEWEXE.H, line 320.

| Property | Value |
| --- | --- |
| Kind | struct |
| File | [WIN31/CORE/KERNEL/NEWEXE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/NEWEXE.H#L320) |
| Lines | 320-340 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Members detected | 6 |

## Declaration

```c

#define RT_ID( x )   (x).rt_id
#define RT_NRES( x ) (x).rt_nres
#define RT_PROC( x ) (x).rt_proc

/* Resource name information block */
struct rsrc_nameinfo
    {
    /* The following two fields must be shifted left by the value of  */
    /* the rs_align field to compute their actual value.  This allows */
    /* resources to be larger than 64k, but they do not need to be    */
    /* aligned on 512 byte boundaries, the way segments are           */
    unsigned short rn_offset;   /* file offset to resource data */
    unsigned short rn_length;   /* length of resource data */
    unsigned short rn_flags;    /* resource flags */
    unsigned short rn_id;       /* resource name id */
    unsigned short rn_handle;   /* If loaded, then global handle */
    unsigned short rn_usage;    /* Initially zero.  Number of times */
                                /* the handle for this resource has */
                                /* been given out */
    };
```
## Where it is used

- [LoadExeHeader](/functions/win31-core-kernel/loadexeheader-78b75471)
- [ILoadResource](/functions/win31-core-kernel/iloadresource-ee079cf4)
- [ISetResourceHandler](/functions/win31-core-kernel/isetresourcehandler-07043e9f)
- [IFindResource](/functions/win31-core-kernel/ifindresource-88ab5a07)
- [PreloadResources](/functions/win31-core-kernel/preloadresources-49b32d66)
