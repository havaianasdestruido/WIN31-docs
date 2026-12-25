---
title: "LCOMPACT.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/LCOMPACT.ASM in module WIN31/CORE/KERNEL, 851 lines. Signature, definition, callers and call sites for LCOMPACT.ASM in the…"
keywords:
  - "LCOMPACT.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/lcompact-asm-b448146b"
sidebar_label: "LCOMPACT.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/LCOMPACT.ASM in module WIN31/CORE/KERNEL, 851 lines. Signature, definition, callers and call sites for LCOMPACT.ASM in the\\u2026\",\"headline\":\"LCOMPACT.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LCOMPACT.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/lcompact-asm-b448146b\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/lcompact-asm-b448146b\",\"name\":\"LCOMPACT.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/LCOMPACT.ASM

x86 assembly file WIN31/CORE/KERNEL/LCOMPACT.ASM in module WIN31/CORE/KERNEL, 851 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 851 |
| Bytes | 25115 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 7 |
| Link to source | [WIN31/CORE/KERNEL/LCOMPACT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LCOMPACT.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [lmove](/functions/win31-core-kernel/lmove-2e8840f2) | 52 | asm proc | external (PUBLIC) |
| [lbestfit](/functions/win31-core-kernel/lbestfit-537a26d0) | 118 | asm proc | external (PUBLIC) |
| [lcompact](/functions/win31-core-kernel/lcompact-bf5edf90) | 193 | asm proc | external (PUBLIC) |
| [lshrink](/functions/win31-core-kernel/lshrink-546e9644) | 467 | asm proc | external (PUBLIC) |
| [foo](/functions/win31-core-kernel/foo-3c88d1d7) | 636 | asm label | external (global label) |
| [lfirstfit](/functions/win31-core-kernel/lfirstfit-64bcd1d0) | 711 | asm proc | external (PUBLIC) |
| [slide_sentenal](/functions/win31-core-kernel/slide-sentenal-0b30b9a2) | 769 | asm proc | external (PUBLIC) |
