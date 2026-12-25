---
title: "DISKIO.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/DISKIO.ASM in module WIN31/CORE/KERNEL, 126 lines. Signature, definition, callers and call sites for DISKIO.ASM in the…"
keywords:
  - "DISKIO.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/diskio-asm-6e76c453"
sidebar_label: "DISKIO.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/DISKIO.ASM in module WIN31/CORE/KERNEL, 126 lines. Signature, definition, callers and call sites for DISKIO.ASM in the\\u2026\",\"headline\":\"DISKIO.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"DISKIO.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/diskio-asm-6e76c453\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/diskio-asm-6e76c453\",\"name\":\"DISKIO.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/DISKIO.ASM

x86 assembly file WIN31/CORE/KERNEL/DISKIO.ASM in module WIN31/CORE/KERNEL, 126 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 126 |
| Bytes | 2361 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 8 |
| Link to source | [WIN31/CORE/KERNEL/DISKIO.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/DISKIO.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [I_lopen](/functions/win31-core-kernel/i-lopen-aef97a7b) | 13 | asm proc | external (PUBLIC) |
| [I_lcreat](/functions/win31-core-kernel/i-lcreat-d1977f5e) | 22 | asm proc | external (PUBLIC) |
| [loccommon](/functions/win31-core-kernel/loccommon-ea91fc1d) | 32 | asm proc | external (PUBLIC) |
| [I_lclose](/functions/win31-core-kernel/i-lclose-c7dcd9c1) | 56 | asm proc | external (PUBLIC) |
| [I_llseek](/functions/win31-core-kernel/i-llseek-a9735876) | 70 | asm proc | external (PUBLIC) |
| [I_lwrite](/functions/win31-core-kernel/i-lwrite-29363232) | 89 | asm proc | external (PUBLIC) |
| [I_lread](/functions/win31-core-kernel/i-lread-fe71751e) | 98 | asm proc | external (PUBLIC) |
| [_lrw](/functions/win31-core-kernel/lrw-3c727113) | 108 | asm proc | external (PUBLIC) |
