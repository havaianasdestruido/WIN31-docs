---
title: "OFSTRUCT (KERNEL)"
description: "struct OFSTRUCT declared in WIN31/CORE/KERNEL/KERNEL.H, line 351. Signature, definition, callers and call sites for OFSTRUCT in the documented Windows 3.1…"
keywords:
  - "OFSTRUCT"
  - "struct"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
slug: "/types/win31-core-kernel/ofstruct-49d0792e"
sidebar_label: "OFSTRUCT"
kind: "struct"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"struct OFSTRUCT declared in WIN31/CORE/KERNEL/KERNEL.H, line 351. Signature, definition, callers and call sites for OFSTRUCT in the documented Windows 3.1\\u2026\",\"headline\":\"OFSTRUCT (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"OFSTRUCT, struct, WIN31/CORE/KERNEL, Windows 3.1 Source\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel/ofstruct-49d0792e\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/types\",\"name\":\"Types\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel/ofstruct-49d0792e\",\"name\":\"OFSTRUCT\",\"position\":4}]}]"}} />
</Head>

# OFSTRUCT

struct OFSTRUCT declared in WIN31/CORE/KERNEL/KERNEL.H, line 351.

| Property | Value |
| --- | --- |
| Kind | struct |
| File | [WIN31/CORE/KERNEL/KERNEL.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/KERNEL.H#L351) |
| Lines | 351-359 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Members detected | 5 |

## Declaration

```c

typedef struct  {
        BYTE    cBytes;                 /* length of structure */
        BYTE    fFixedDisk;             /* non-zero if file located on non- */
                                        /* removeable media */
        WORD    nErrCode;               /* DOS error code if OpenFile fails */
        BYTE    reserved[ 4 ];
        BYTE    szPathName[ 128 ];
} OFSTRUCT;
```
## Where it is used

- [IOpenFile](/functions/win31-core-kernel/iopenfile-964761b7)
- [ReOpenFile](/functions/win31-core-kernel/reopenfile-5aa4c711)
- [SuccessCleanup](/functions/win31-core-kernel/successcleanup-a91b869e)
- [ErrorReturn](/functions/win31-core-kernel/errorreturn-18852e9a)
- [FlushDirtyFile](/functions/win31-core-kernel/flushdirtyfile-3aafabc2)
- [SetPrivateProInfo](/functions/win31-core-kernel/setprivateproinfo-5c39e97c)
