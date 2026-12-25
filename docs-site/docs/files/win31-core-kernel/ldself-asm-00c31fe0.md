---
title: "LDSELF.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/LDSELF.ASM in module WIN31/CORE/KERNEL, 561 lines. Signature, definition, callers and call sites for LDSELF.ASM in the…"
keywords:
  - "LDSELF.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/ldself-asm-00c31fe0"
sidebar_label: "LDSELF.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/LDSELF.ASM in module WIN31/CORE/KERNEL, 561 lines. Signature, definition, callers and call sites for LDSELF.ASM in the\\u2026\",\"headline\":\"LDSELF.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LDSELF.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/ldself-asm-00c31fe0\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/ldself-asm-00c31fe0\",\"name\":\"LDSELF.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/LDSELF.ASM

x86 assembly file WIN31/CORE/KERNEL/LDSELF.ASM in module WIN31/CORE/KERNEL, 561 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 561 |
| Bytes | 10783 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 19 |
| Link to source | [WIN31/CORE/KERNEL/LDSELF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDSELF.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [FarEntProcAddress](/functions/win31-core-kernel/farentprocaddress-a61eaff2) | 37 | asm proc | external (PUBLIC) |
| [AppLoaderEntProcAddress](/functions/win31-core-kernel/apploaderentprocaddress-e1df9adf) | 57 | asm proc | external (PUBLIC) |
| [FarFindOrdinal](/functions/win31-core-kernel/farfindordinal-9c60f4bf) | 69 | asm proc | external (PUBLIC) |
| [FarLoadSegment](/functions/win31-core-kernel/farloadsegment-c090f7ec) | 79 | asm proc | external (PUBLIC) |
| [FarAllocSeg](/functions/win31-core-kernel/farallocseg-be1451a4) | 90 | asm proc | external (PUBLIC) |
| [FarDeleteTask](/functions/win31-core-kernel/fardeletetask-2069ec67) | 98 | asm proc | external (PUBLIC) |
| [FarUnlinkObject](/functions/win31-core-kernel/farunlinkobject-0b6526cb) | 106 | asm proc | external (PUBLIC) |
| [FarMyLower](/functions/win31-core-kernel/farmylower-0874c0e0) | 113 | asm proc | external (PUBLIC) |
| [FarMyUpper](/functions/win31-core-kernel/farmyupper-822f356e) | 120 | asm proc | external (PUBLIC) |
| [FarMyAlloc](/functions/win31-core-kernel/farmyalloc-8cfdd79c) | 127 | asm proc | external (PUBLIC) |
| [FarMyAllocLinear](/functions/win31-core-kernel/farmyalloclinear-10933a43) | 137 | asm proc | external (PUBLIC) |
| [FarMyLock](/functions/win31-core-kernel/farmylock-dace122d) | 146 | asm proc | external (PUBLIC) |
| [FarMyFree](/functions/win31-core-kernel/farmyfree-9b803853) | 154 | asm proc | external (PUBLIC) |
| [Far_genter](/functions/win31-core-kernel/far-genter-c610e393) | 161 | asm proc | external (PUBLIC) |
| [Far_lalign](/functions/win31-core-kernel/far-lalign-cd46c18d) | 168 | asm proc | external (PUBLIC) |
| [Far_lrepsetup](/functions/win31-core-kernel/far-lrepsetup-d9b73cc8) | 175 | asm proc | external (PUBLIC) |
| [Far_lfillCC](/functions/win31-core-kernel/far-lfillcc-e03f6f49) | 184 | asm proc | external (PUBLIC) |
| [LKExeHeader](/functions/win31-core-kernel/lkexeheader-c2f6c232) | 227 | asm proc | external (PUBLIC) |
| [LKAllocSegs](/functions/win31-core-kernel/lkallocsegs-17abf024) | 480 | asm proc | external (PUBLIC) |
