---
title: "LDAUX.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/LDAUX.ASM in module WIN31/CORE/KERNEL, 854 lines. Signature, definition, callers and call sites for LDAUX.ASM in the…"
keywords:
  - "LDAUX.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/ldaux-asm-a1661020"
sidebar_label: "LDAUX.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/LDAUX.ASM in module WIN31/CORE/KERNEL, 854 lines. Signature, definition, callers and call sites for LDAUX.ASM in the\\u2026\",\"headline\":\"LDAUX.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LDAUX.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/ldaux-asm-a1661020\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/ldaux-asm-a1661020\",\"name\":\"LDAUX.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/LDAUX.ASM

x86 assembly file WIN31/CORE/KERNEL/LDAUX.ASM in module WIN31/CORE/KERNEL, 854 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 854 |
| Bytes | 17073 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 13 |
| Link to source | [WIN31/CORE/KERNEL/LDAUX.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDAUX.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [GetSegPtr](/functions/win31-core-kernel/getsegptr-3c8de193) | 82 | asm proc | external (PUBLIC) |
| [IGetCodeInfo](/functions/win31-core-kernel/igetcodeinfo-90dde7fd) | 169 | asm proc | external (PUBLIC) |
| [GetCodeHandle](/functions/win31-core-kernel/getcodehandle-fbddd3e5) | 202 | asm proc | external (PUBLIC) |
| [CallProcInstance](/functions/win31-core-kernel/callprocinstance-da458f5e) | 226 | asm proc | external (PUBLIC) |
| [CopyName](/functions/win31-core-kernel/copyname-5f8738c9) | 257 | asm proc | external (PUBLIC) |
| [IGetProcAddress](/functions/win31-core-kernel/igetprocaddress-0786d14f) | 300 | asm proc | external (PUBLIC) |
| [IGetModuleHandle](/functions/win31-core-kernel/igetmodulehandle-95dcf8c4) | 389 | asm proc | external (PUBLIC) |
| [IGetModuleFileName](/functions/win31-core-kernel/igetmodulefilename-97df8357) | 457 | asm proc | external (PUBLIC) |
| [IGetModuleUsage](/functions/win31-core-kernel/igetmoduleusage-d5bdcc99) | 497 | asm proc | external (PUBLIC) |
| [IGetInstanceData](/functions/win31-core-kernel/igetinstancedata-f771a8a5) | 513 | asm proc | external (PUBLIC) |
| [IMakeProcInstance](/functions/win31-core-kernel/imakeprocinstance-9d35fdd7) | 593 | asm proc | external (PUBLIC) |
| [IFreeProcInstance](/functions/win31-core-kernel/ifreeprocinstance-96c1b28c) | 768 | asm proc | external (PUBLIC) |
| [DefineHandleTable](/functions/win31-core-kernel/definehandletable-b25760e3) | 814 | asm proc | external (PUBLIC) |
