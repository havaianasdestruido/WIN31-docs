---
title: "I21ENTRY.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/I21ENTRY.ASM in module WIN31/CORE/KERNEL, 878 lines. Signature, definition, callers and call sites for I21ENTRY.ASM in the…"
keywords:
  - "I21ENTRY.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/i21entry-asm-a1c358b4"
sidebar_label: "I21ENTRY.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/I21ENTRY.ASM in module WIN31/CORE/KERNEL, 878 lines. Signature, definition, callers and call sites for I21ENTRY.ASM in the\\u2026\",\"headline\":\"I21ENTRY.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"I21ENTRY.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/i21entry-asm-a1c358b4\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/i21entry-asm-a1c358b4\",\"name\":\"I21ENTRY.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/I21ENTRY.ASM

x86 assembly file WIN31/CORE/KERNEL/I21ENTRY.ASM in module WIN31/CORE/KERNEL, 878 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 878 |
| Bytes | 19909 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 10 |
| Link to source | [WIN31/CORE/KERNEL/I21ENTRY.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/I21ENTRY.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [DosTrap1](/functions/win31-core-kernel/dostrap1-6f447f17) | 84 | asm label | external (global label) |
| [Int21Entry](/functions/win31-core-kernel/int21entry-b6eaa509) | 234 | asm proc | external (PUBLIC) |
| [not_supported](/functions/win31-core-kernel/not-supported-c4f8fcb1) | 348 | asm proc | external (PUBLIC) |
| [PassOnThrough](/functions/win31-core-kernel/passonthrough-da3006a1) | 392 | asm proc | external (PUBLIC) |
| [final_call_for_DOS](/functions/win31-core-kernel/final-call-for-dos-1f05948e) | 400 | asm label | external (global label) |
| [far_real_dos](/functions/win31-core-kernel/far-real-dos-92d9176a) | 613 | asm proc | external (PUBLIC) |
| [real_dos](/functions/win31-core-kernel/real-dos-533e4c5a) | 619 | asm proc | external (PUBLIC) |
| [PrevROMInt21Proc](/functions/win31-core-kernel/prevromint21proc-7b99ac14) | 804 | asm proc | external (PUBLIC) |
| [NoHookDOSCall](/functions/win31-core-kernel/nohookdoscall-5a75a551) | 845 | asm proc | external (PUBLIC) |
| [DOS3CALL](/functions/win31-core-kernel/dos3call-0677a674) | 869 | asm proc | external (PUBLIC) |

## Function-like macros

| Macro | Parameters | Line |
| --- | --- | --- |
| `entry` | (fred) | 72 |
