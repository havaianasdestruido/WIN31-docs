---
title: "GPFIX.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/GPFIX.ASM in module WIN31/CORE/KERNEL, 436 lines. Signature, definition, callers and call sites for GPFIX.ASM in the…"
keywords:
  - "GPFIX.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/gpfix-asm-555ea1b2"
sidebar_label: "GPFIX.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/GPFIX.ASM in module WIN31/CORE/KERNEL, 436 lines. Signature, definition, callers and call sites for GPFIX.ASM in the\\u2026\",\"headline\":\"GPFIX.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GPFIX.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/gpfix-asm-555ea1b2\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/gpfix-asm-555ea1b2\",\"name\":\"GPFIX.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/GPFIX.ASM

x86 assembly file WIN31/CORE/KERNEL/GPFIX.ASM in module WIN31/CORE/KERNEL, 436 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 436 |
| Bytes | 9231 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 8 |
| Link to source | [WIN31/CORE/KERNEL/GPFIX.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/GPFIX.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [IsBadReadPtr](/functions/win31-core-kernel/isbadreadptr-eeb9d55f) | 55 | asm proc | external (PUBLIC) |
| [IsBadWritePtr](/functions/win31-core-kernel/isbadwriteptr-0e47fc9a) | 82 | asm proc | external (PUBLIC) |
| [IsBadHugeReadPtr](/functions/win31-core-kernel/isbadhugereadptr-23a1a41f) | 109 | asm proc | external (PUBLIC) |
| [IsBadHugeWritePtr](/functions/win31-core-kernel/isbadhugewriteptr-851eeec7) | 154 | asm proc | external (PUBLIC) |
| [IsBadCodePtr](/functions/win31-core-kernel/isbadcodeptr-76923ce4) | 199 | asm proc | external (PUBLIC) |
| [IsBadStringPtr](/functions/win31-core-kernel/isbadstringptr-1ec1841a) | 230 | asm proc | external (PUBLIC) |
| [HasGPHandler](/functions/win31-core-kernel/hasgphandler-e6673c4f) | 310 | asm proc | external (PUBLIC) |
| [IsSharedSelector](/functions/win31-core-kernel/issharedselector-486d847e) | 418 | asm proc | external (PUBLIC) |
