---
title: "3GLRU.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/3GLRU.ASM in module WIN31/CORE/KERNEL, 591 lines. Signature, definition, callers and call sites for 3GLRU.ASM in the…"
keywords:
  - "3GLRU.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/3glru-asm-d0a6b95e"
sidebar_label: "3GLRU.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/3GLRU.ASM in module WIN31/CORE/KERNEL, 591 lines. Signature, definition, callers and call sites for 3GLRU.ASM in the\\u2026\",\"headline\":\"3GLRU.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"3GLRU.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/3glru-asm-d0a6b95e\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/3glru-asm-d0a6b95e\",\"name\":\"3GLRU.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/3GLRU.ASM

x86 assembly file WIN31/CORE/KERNEL/3GLRU.ASM in module WIN31/CORE/KERNEL, 591 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 591 |
| Bytes | 12380 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 9 |
| Link to source | [WIN31/CORE/KERNEL/3GLRU.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GLRU.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [lrusweep](/functions/win31-core-kernel/lrusweep-c293e7a7) | 77 | asm proc | external (PUBLIC) |
| [LRUInsert](/functions/win31-core-kernel/lruinsert-fe90b993) | 197 | asm proc | external (PUBLIC) |
| [LRUDelete](/functions/win31-core-kernel/lrudelete-465ccd0f) | 235 | asm proc | external (PUBLIC) |
| [glruSetup](/functions/win31-core-kernel/glrusetup-b651c382) | 276 | asm proc | external (PUBLIC) |
| [glrutop](/functions/win31-core-kernel/glrutop-7c6294db) | 327 | asm proc | external (PUBLIC) |
| [glrubot](/functions/win31-core-kernel/glrubot-07528d95) | 379 | asm proc | external (PUBLIC) |
| [glruadd](/functions/win31-core-kernel/glruadd-47fd9155) | 435 | asm proc | external (PUBLIC) |
| [glrudel](/functions/win31-core-kernel/glrudel-2154fe4a) | 487 | asm proc | external (PUBLIC) |
| [check_lru_list](/functions/win31-core-kernel/check-lru-list-89cb344c) | 539 | asm proc | external (PUBLIC) |
