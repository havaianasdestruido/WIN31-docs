---
title: "new_rsrc (KERNEL)"
description: "struct new_rsrc declared in WIN31/CORE/KERNEL/NEWEXE.H, line 341. Signature, definition, callers and call sites for new_rsrc in the documented Windows 3.1…"
keywords:
  - "new_rsrc"
  - "struct"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
slug: "/types/win31-core-kernel/new-rsrc-b5fef6b9"
sidebar_label: "new_rsrc"
kind: "struct"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"struct new_rsrc declared in WIN31/CORE/KERNEL/NEWEXE.H, line 341. Signature, definition, callers and call sites for new_rsrc in the documented Windows 3.1\\u2026\",\"headline\":\"new_rsrc (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"new_rsrc, struct, WIN31/CORE/KERNEL, Windows 3.1 Source\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel/new-rsrc-b5fef6b9\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/types\",\"name\":\"Types\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel/new-rsrc-b5fef6b9\",\"name\":\"new_rsrc\",\"position\":4}]}]"}} />
</Head>

# new_rsrc

struct new_rsrc declared in WIN31/CORE/KERNEL/NEWEXE.H, line 341.

| Property | Value |
| --- | --- |
| Kind | struct |
| File | [WIN31/CORE/KERNEL/NEWEXE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/NEWEXE.H#L341) |
| Lines | 341-369 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Members detected | 2 |

## Declaration

```c

#define RN_OFFSET( x ) (x).rn_offset
#define RN_LENGTH( x ) (x).rn_length
#define RN_FLAGS( x )  (x).rn_flags
#define RN_ID( x )     (x).rn_id
#define RN_HANDLE( x ) (x).rn_handle
#define RN_USAGE( x )  (x).rn_usage

#define RSORDID     0x8000      /* if high bit of ID set then integer id */
                                /* otherwise ID is offset of string from
                                   the beginning of the resource table */

                                /* Ideally these are the same as the */
                                /* corresponding segment flags */
#define RNMOVE      0x0010      /* Moveable resource */
#define RNPURE      0x0020      /* Pure (read-only) resource */
#define RNPRELOAD   0x0040      /* Preloaded resource */
#define RNDISCARD   0x1000      /* Discard bit for resource */

#define RNLOADED    0x0004	/* True if handler proc return handle */

#define RNCOMPR     0x0200	/* Resource is compressed in ROM */

/* Resource table */
struct new_rsrc
    {
    unsigned short rs_align;    /* alignment shift count for resources */
    struct rsrc_typeinfo rs_typeinfo;
    };
```
## Where it is used

- [LoadExeHeader](/functions/win31-core-kernel/loadexeheader-78b75471)
- [ILoadResource](/functions/win31-core-kernel/iloadresource-ee079cf4)
- [GetResOrd](/functions/win31-core-kernel/getresord-f4ef41d4)
- [ISetResourceHandler](/functions/win31-core-kernel/isetresourcehandler-07043e9f)
- [IFindResource](/functions/win31-core-kernel/ifindresource-88ab5a07)
- [PreloadResources](/functions/win31-core-kernel/preloadresources-49b32d66)
