---
title: "ENABLE.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/ENABLE.ASM in module WIN31/CORE/KERNEL, 609 lines. Signature, definition, callers and call sites for ENABLE.ASM in the…"
keywords:
  - "ENABLE.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/enable-asm-0ff95e80"
sidebar_label: "ENABLE.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/ENABLE.ASM in module WIN31/CORE/KERNEL, 609 lines. Signature, definition, callers and call sites for ENABLE.ASM in the\\u2026\",\"headline\":\"ENABLE.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"ENABLE.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/enable-asm-0ff95e80\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/enable-asm-0ff95e80\",\"name\":\"ENABLE.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/ENABLE.ASM

x86 assembly file WIN31/CORE/KERNEL/ENABLE.ASM in module WIN31/CORE/KERNEL, 609 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 609 |
| Bytes | 13407 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 4 |
| Link to source | [WIN31/CORE/KERNEL/ENABLE.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/ENABLE.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [InternalEnableDOS](/functions/win31-core-kernel/internalenabledos-9a0086fb) | 120 | asm proc | external (PUBLIC) |
| [InternalDisableDOS](/functions/win31-core-kernel/internaldisabledos-4bec4f22) | 273 | asm proc | external (PUBLIC) |
| [DisableKernel](/functions/win31-core-kernel/disablekernel-fd705650) | 408 | asm proc | external (PUBLIC) |
| [ExitKernel](/functions/win31-core-kernel/exitkernel-66de7dbe) | 511 | asm proc | external (PUBLIC) |

## Function-like macros

| Macro | Parameters | Line |
| --- | --- | --- |
| `SetWinVec` | (vec) | 105 |
| `ReSetDOSVec` | (vec) | 264 |
