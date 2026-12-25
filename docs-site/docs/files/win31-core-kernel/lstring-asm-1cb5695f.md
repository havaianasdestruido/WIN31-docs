---
title: "LSTRING.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/LSTRING.ASM in module WIN31/CORE/KERNEL, 608 lines. Signature, definition, callers and call sites for LSTRING.ASM in the…"
keywords:
  - "LSTRING.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/lstring-asm-1cb5695f"
sidebar_label: "LSTRING.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/LSTRING.ASM in module WIN31/CORE/KERNEL, 608 lines. Signature, definition, callers and call sites for LSTRING.ASM in the\\u2026\",\"headline\":\"LSTRING.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LSTRING.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/lstring-asm-1cb5695f\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/lstring-asm-1cb5695f\",\"name\":\"LSTRING.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/LSTRING.ASM

x86 assembly file WIN31/CORE/KERNEL/LSTRING.ASM in module WIN31/CORE/KERNEL, 608 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 608 |
| Bytes | 12351 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 15 |
| Link to source | [WIN31/CORE/KERNEL/LSTRING.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LSTRING.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [lstrfinish](/functions/win31-core-kernel/lstrfinish-671d6ef0) | 70 | asm proc | internal |
| [lstrcpyn](/functions/win31-core-kernel/lstrcpyn-c69eae87) | 80 | asm proc | external (PUBLIC) |
| [lstrncpy](/functions/win31-core-kernel/lstrncpy-81c072eb) | 121 | asm proc | external (PUBLIC) |
| [AnsiUpper](/functions/win31-core-kernel/ansiupper-c7b15f3d) | 279 | asm label | external (global label) |
| [AnsiLower](/functions/win31-core-kernel/ansilower-47b8c354) | 282 | asm label | external (global label) |
| [AnsiPrev](/functions/win31-core-kernel/ansiprev-febd8e24) | 285 | asm label | external (global label) |
| [AnsiNext](/functions/win31-core-kernel/ansinext-6dc598b9) | 288 | asm label | external (global label) |
| [MyUpper](/functions/win31-core-kernel/myupper-63cdc11c) | 331 | asm label | external (global label) |
| [MyLower](/functions/win31-core-kernel/mylower-21249520) | 358 | asm label | external (global label) |
| [IsDBCSLeadByte](/functions/win31-core-kernel/isdbcsleadbyte-1e277b1e) | 391 | asm proc | external (PUBLIC) |
| [GetDBCSEnv](/functions/win31-core-kernel/getdbcsenv-200acbac) | 441 | asm proc | external (PUBLIC) |
| [MyIsDBCSLeadByte](/functions/win31-core-kernel/myisdbcsleadbyte-653af6df) | 516 | asm label | external (global label) |
| [FarMyIsDBCSLeadByte](/functions/win31-core-kernel/farmyisdbcsleadbyte-f303f0a2) | 555 | asm proc | external (PUBLIC) |
| [MyIsDBCSTrailByte](/functions/win31-core-kernel/myisdbcstrailbyte-f00e9673) | 562 | asm proc | external (PUBLIC) |
| [FarMyIsDBCSTrailByte](/functions/win31-core-kernel/farmyisdbcstrailbyte-227375f8) | 601 | asm proc | external (PUBLIC) |
