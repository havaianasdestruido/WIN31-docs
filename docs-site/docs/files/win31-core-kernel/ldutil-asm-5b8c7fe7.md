---
title: "LDUTIL.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/LDUTIL.ASM in module WIN31/CORE/KERNEL, 1315 lines. Signature, definition, callers and call sites for LDUTIL.ASM in the…"
keywords:
  - "LDUTIL.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/ldutil-asm-5b8c7fe7"
sidebar_label: "LDUTIL.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/LDUTIL.ASM in module WIN31/CORE/KERNEL, 1315 lines. Signature, definition, callers and call sites for LDUTIL.ASM in the\\u2026\",\"headline\":\"LDUTIL.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LDUTIL.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/ldutil-asm-5b8c7fe7\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/ldutil-asm-5b8c7fe7\",\"name\":\"LDUTIL.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/LDUTIL.ASM

x86 assembly file WIN31/CORE/KERNEL/LDUTIL.ASM in module WIN31/CORE/KERNEL, 1315 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 1315 |
| Bytes | 24492 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 18 |
| Link to source | [WIN31/CORE/KERNEL/LDUTIL.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDUTIL.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [SafeCall](/functions/win31-core-kernel/safecall-436fbf5c) | 68 | asm proc | external (PUBLIC) |
| [GetExePtr](/functions/win31-core-kernel/getexeptr-df56a2cf) | 104 | asm proc | external (PUBLIC) |
| [GetExpWinVer](/functions/win31-core-kernel/getexpwinver-756f4241) | 200 | asm proc | external (PUBLIC) |
| [MyAllocLinear](/functions/win31-core-kernel/myalloclinear-867f7c2a) | 250 | asm proc | external (PUBLIC) |
| [MyAlloc](/functions/win31-core-kernel/myalloc-d1894915) | 262 | asm proc | external (PUBLIC) |
| [MyFree](/functions/win31-core-kernel/myfree-59c0f13d) | 362 | asm proc | external (PUBLIC) |
| [EntProcAddress](/functions/win31-core-kernel/entprocaddress-20a4056c) | 435 | asm proc | external (PUBLIC) |
| [FindOrdinal](/functions/win31-core-kernel/findordinal-0910faa2) | 589 | asm proc | external (PUBLIC) |
| [FindROMNRTable](/functions/win31-core-kernel/findromnrtable-653fdaaa) | 817 | asm proc | external (PUBLIC) |
| [ResidentFindExeFile](/functions/win31-core-kernel/residentfindexefile-0c39b709) | 844 | asm proc | external (PUBLIC) |
| [FindExeFile](/functions/win31-core-kernel/findexefile-5df34110) | 941 | asm proc | external (PUBLIC) |
| [FindExeInfo](/functions/win31-core-kernel/findexeinfo-2d0b4584) | 950 | asm proc | external (PUBLIC) |
| [FarFindExeInfo](/functions/win31-core-kernel/farfindexeinfo-47afe019) | 978 | asm proc | external (PUBLIC) |
| [IncExeUsage](/functions/win31-core-kernel/incexeusage-d1810efa) | 991 | asm proc | external (PUBLIC) |
| [DecExeUsage](/functions/win31-core-kernel/decexeusage-fce24f3f) | 1124 | asm proc | external (PUBLIC) |
| [StartProcAddress](/functions/win31-core-kernel/startprocaddress-5622b443) | 1238 | asm proc | external (PUBLIC) |
| [GetStackPtr](/functions/win31-core-kernel/getstackptr-f107c7d8) | 1261 | asm proc | external (PUBLIC) |
| [GetInstance](/functions/win31-core-kernel/getinstance-684d02c7) | 1297 | asm proc | external (PUBLIC) |
