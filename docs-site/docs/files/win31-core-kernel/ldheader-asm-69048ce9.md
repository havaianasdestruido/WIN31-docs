---
title: "LDHEADER.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/LDHEADER.ASM in module WIN31/CORE/KERNEL, 853 lines. Signature, definition, callers and call sites for LDHEADER.ASM in the…"
keywords:
  - "LDHEADER.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/ldheader-asm-69048ce9"
sidebar_label: "LDHEADER.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/LDHEADER.ASM in module WIN31/CORE/KERNEL, 853 lines. Signature, definition, callers and call sites for LDHEADER.ASM in the\\u2026\",\"headline\":\"LDHEADER.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LDHEADER.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/ldheader-asm-69048ce9\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/ldheader-asm-69048ce9\",\"name\":\"LDHEADER.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/LDHEADER.ASM

x86 assembly file WIN31/CORE/KERNEL/LDHEADER.ASM in module WIN31/CORE/KERNEL, 853 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 853 |
| Bytes | 18548 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 8 |
| Link to source | [WIN31/CORE/KERNEL/LDHEADER.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDHEADER.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [LoadExeHeader](/functions/win31-core-kernel/loadexeheader-78b75471) | 78 | asm proc | external (PUBLIC) |
| [FixFlags](/functions/win31-core-kernel/fixflags-76d911ba) | 638 | asm label | external (global label) |
| [leh_patchnext](/functions/win31-core-kernel/leh-patchnext-cd9e3ad8) | 702 | asm label | external (global label) |
| [leh_data](/functions/win31-core-kernel/leh-data-7d19a806) | 710 | asm label | external (global label) |
| [leh_code](/functions/win31-core-kernel/leh-code-a7da472d) | 720 | asm label | external (global label) |
| [leh_code_fixed](/functions/win31-core-kernel/leh-code-fixed-b533847b) | 739 | asm label | external (global label) |
| [leh_patchdone](/functions/win31-core-kernel/leh-patchdone-4c613022) | 744 | asm label | external (global label) |
| [leh_slow](/functions/win31-core-kernel/leh-slow-7d4bce43) | 832 | asm label | external (global label) |
