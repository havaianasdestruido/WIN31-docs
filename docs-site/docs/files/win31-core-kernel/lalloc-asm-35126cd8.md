---
title: "LALLOC.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/LALLOC.ASM in module WIN31/CORE/KERNEL, 835 lines. Signature, definition, callers and call sites for LALLOC.ASM in the…"
keywords:
  - "LALLOC.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/lalloc-asm-35126cd8"
sidebar_label: "LALLOC.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/LALLOC.ASM in module WIN31/CORE/KERNEL, 835 lines. Signature, definition, callers and call sites for LALLOC.ASM in the\\u2026\",\"headline\":\"LALLOC.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LALLOC.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/lalloc-asm-35126cd8\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/lalloc-asm-35126cd8\",\"name\":\"LALLOC.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/LALLOC.ASM

x86 assembly file WIN31/CORE/KERNEL/LALLOC.ASM in module WIN31/CORE/KERNEL, 835 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 835 |
| Bytes | 19546 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 10 |
| Link to source | [WIN31/CORE/KERNEL/LALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LALLOC.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [ljoin](/functions/win31-core-kernel/ljoin-9a7c3f25) | 59 | asm proc | external (PUBLIC) |
| [lrepsetup](/functions/win31-core-kernel/lrepsetup-c4b74dba) | 139 | asm proc | external (PUBLIC) |
| [lzero](/functions/win31-core-kernel/lzero-278f25b8) | 178 | asm proc | external (PUBLIC) |
| [lallocfill](/functions/win31-core-kernel/lallocfill-8e3f4f9e) | 211 | asm proc | external (PUBLIC) |
| [lalloc](/functions/win31-core-kernel/lalloc-8f916b0e) | 268 | asm proc | external (PUBLIC) |
| [lfree](/functions/win31-core-kernel/lfree-6860f777) | 509 | asm proc | external (PUBLIC) |
| [lfreeadd](/functions/win31-core-kernel/lfreeadd-f9a0b943) | 589 | asm proc | external (PUBLIC) |
| [lfreedelete](/functions/win31-core-kernel/lfreedelete-64ebbf6a) | 684 | asm proc | external (PUBLIC) |
| [lfillCC](/functions/win31-core-kernel/lfillcc-6a9632c1) | 732 | asm proc | external (PUBLIC) |
| [lcheckCC](/functions/win31-core-kernel/lcheckcc-9d535f3c) | 796 | asm proc | external (PUBLIC) |
