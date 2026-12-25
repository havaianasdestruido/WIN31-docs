---
title: "MISCAPI.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/MISCAPI.ASM in module WIN31/CORE/KERNEL, 475 lines. Signature, definition, callers and call sites for MISCAPI.ASM in the…"
keywords:
  - "MISCAPI.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/miscapi-asm-cb24f2b0"
sidebar_label: "MISCAPI.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/MISCAPI.ASM in module WIN31/CORE/KERNEL, 475 lines. Signature, definition, callers and call sites for MISCAPI.ASM in the\\u2026\",\"headline\":\"MISCAPI.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"MISCAPI.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/miscapi-asm-cb24f2b0\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/miscapi-asm-cb24f2b0\",\"name\":\"MISCAPI.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/MISCAPI.ASM

x86 assembly file WIN31/CORE/KERNEL/MISCAPI.ASM in module WIN31/CORE/KERNEL, 475 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 475 |
| Bytes | 10552 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 10 |
| Link to source | [WIN31/CORE/KERNEL/MISCAPI.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/MISCAPI.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [A20Proc](/functions/win31-core-kernel/a20proc-03de8f48) | 70 | asm proc | external (PUBLIC) |
| [NETBIOSCALL](/functions/win31-core-kernel/netbioscall-e7189fb6) | 94 | asm proc | external (PUBLIC) |
| [ISetHandleCount](/functions/win31-core-kernel/isethandlecount-f608c496) | 117 | asm proc | external (PUBLIC) |
| [GetSetKernelDOSProc](/functions/win31-core-kernel/getsetkerneldosproc-56cde3ec) | 220 | asm proc | external (PUBLIC) |
| [FatalExitHook](/functions/win31-core-kernel/fatalexithook-31930671) | 260 | asm proc | external (PUBLIC) |
| [GetLastCriticalError](/functions/win31-core-kernel/getlastcriticalerror-e30e64d9) | 297 | asm proc | external (PUBLIC) |
| [GetAppCompatFlags](/functions/win31-core-kernel/getappcompatflags-883e07aa) | 336 | asm proc | external (PUBLIC) |
| [MyGetAppCompatFlags](/functions/win31-core-kernel/mygetappcompatflags-c40e3d1b) | 360 | asm proc | external (PUBLIC) |
| [SetAppCompatFlags](/functions/win31-core-kernel/setappcompatflags-457e1ec8) | 389 | asm proc | external (PUBLIC) |
| [ValidateCodeSegments](/functions/win31-core-kernel/validatecodesegments-efd9546e) | 468 | asm proc | external (PUBLIC) |
