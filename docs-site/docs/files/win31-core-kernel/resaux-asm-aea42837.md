---
title: "RESAUX.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/RESAUX.ASM in module WIN31/CORE/KERNEL, 1706 lines. Signature, definition, callers and call sites for RESAUX.ASM in the…"
keywords:
  - "RESAUX.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/resaux-asm-aea42837"
sidebar_label: "RESAUX.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/RESAUX.ASM in module WIN31/CORE/KERNEL, 1706 lines. Signature, definition, callers and call sites for RESAUX.ASM in the\\u2026\",\"headline\":\"RESAUX.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"RESAUX.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/resaux-asm-aea42837\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/resaux-asm-aea42837\",\"name\":\"RESAUX.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/RESAUX.ASM

x86 assembly file WIN31/CORE/KERNEL/RESAUX.ASM in module WIN31/CORE/KERNEL, 1706 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 1706 |
| Bytes | 32992 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 20 |
| Link to source | [WIN31/CORE/KERNEL/RESAUX.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/RESAUX.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [DirectResAlloc](/functions/win31-core-kernel/directresalloc-a9a37bb2) | 99 | asm proc | external (PUBLIC) |
| [MyResAlloc](/functions/win31-core-kernel/myresalloc-d4060a7b) | 122 | asm proc | external (PUBLIC) |
| [IAllocResource](/functions/win31-core-kernel/iallocresource-4b24283b) | 148 | asm proc | external (PUBLIC) |
| [ResAlloc](/functions/win31-core-kernel/resalloc-32fda479) | 224 | asm proc | external (PUBLIC) |
| [CopyResource](/functions/win31-core-kernel/copyresource-0aad4717) | 285 | asm proc | external (PUBLIC) |
| [ReadResource](/functions/win31-core-kernel/readresource-76ce7964) | 323 | asm proc | external (PUBLIC) |
| [IAccessResource](/functions/win31-core-kernel/iaccessresource-5f061914) | 368 | asm proc | external (PUBLIC) |
| [InternalAccessResource](/functions/win31-core-kernel/internalaccessresource-572f933e) | 376 | asm proc | external (PUBLIC) |
| [ILockResource](/functions/win31-core-kernel/ilockresource-85dc0f6c) | 461 | asm proc | external (PUBLIC) |
| [IFreeResource](/functions/win31-core-kernel/ifreeresource-e1d30ba3) | 606 | asm proc | external (PUBLIC) |
| [ISizeofResource](/functions/win31-core-kernel/isizeofresource-75370919) | 682 | asm proc | external (PUBLIC) |
| [DefaultResourceHandler](/functions/win31-core-kernel/defaultresourcehandler-ef8ad38d) | 699 | asm proc | external (PUBLIC) |
| [DefROMResHandler](/functions/win31-core-kernel/defromreshandler-afd202d4) | 746 | asm proc | external (PUBLIC) |
| [ILoadResource](/functions/win31-core-kernel/iloadresource-ee079cf4) | 856 | asm proc | external (PUBLIC) |
| [GetResOrd](/functions/win31-core-kernel/getresord-f4ef41d4) | 1020 | asm proc | external (PUBLIC) |
| [OrdinalOrString](/functions/win31-core-kernel/ordinalorstring-422e77db) | 1229 | asm proc | external (PUBLIC) |
| [CmpResStr](/functions/win31-core-kernel/cmpresstr-cfd65480) | 1261 | asm proc | external (PUBLIC) |
| [ISetResourceHandler](/functions/win31-core-kernel/isetresourcehandler-07043e9f) | 1332 | asm proc | external (PUBLIC) |
| [IFindResource](/functions/win31-core-kernel/ifindresource-88ab5a07) | 1437 | asm proc | external (PUBLIC) |
| [PreloadResources](/functions/win31-core-kernel/preloadresources-49b32d66) | 1523 | asm proc | external (PUBLIC) |
