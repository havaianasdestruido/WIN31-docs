---
title: "2GLRU.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/2GLRU.ASM in module WIN31/CORE/KERNEL, 577 lines. Signature, definition, callers and call sites for 2GLRU.ASM in the…"
keywords:
  - "2GLRU.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/2glru-asm-7db57c59"
sidebar_label: "2GLRU.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/2GLRU.ASM in module WIN31/CORE/KERNEL, 577 lines. Signature, definition, callers and call sites for 2GLRU.ASM in the\\u2026\",\"headline\":\"2GLRU.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"2GLRU.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/2glru-asm-7db57c59\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/2glru-asm-7db57c59\",\"name\":\"2GLRU.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/2GLRU.ASM

x86 assembly file WIN31/CORE/KERNEL/2GLRU.ASM in module WIN31/CORE/KERNEL, 577 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 577 |
| Bytes | 11540 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 9 |
| Link to source | [WIN31/CORE/KERNEL/2GLRU.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GLRU.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [lrusweep](/functions/win31-core-kernel/lrusweep-2dab25a0) | 70 | asm proc | external (PUBLIC) |
| [LRUInsert](/functions/win31-core-kernel/lruinsert-e4f3432f) | 150 | asm proc | external (PUBLIC) |
| [LRUDelete](/functions/win31-core-kernel/lrudelete-72aa0155) | 192 | asm proc | external (PUBLIC) |
| [glruSetup](/functions/win31-core-kernel/glrusetup-dd3d03ae) | 245 | asm proc | external (PUBLIC) |
| [glrutop](/functions/win31-core-kernel/glrutop-809bc320) | 294 | asm proc | external (PUBLIC) |
| [glrubot](/functions/win31-core-kernel/glrubot-8b287d3b) | 346 | asm proc | external (PUBLIC) |
| [glruadd](/functions/win31-core-kernel/glruadd-5312482f) | 402 | asm proc | external (PUBLIC) |
| [glrudel](/functions/win31-core-kernel/glrudel-2abe5b61) | 454 | asm proc | external (PUBLIC) |
| [check_lru_list](/functions/win31-core-kernel/check-lru-list-83571eef) | 506 | asm proc | external (PUBLIC) |
