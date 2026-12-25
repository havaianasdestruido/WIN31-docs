---
title: "I21FILE.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/I21FILE.ASM in module WIN31/CORE/KERNEL, 836 lines. Signature, definition, callers and call sites for I21FILE.ASM in the…"
keywords:
  - "I21FILE.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/i21file-asm-6380dd56"
sidebar_label: "I21FILE.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/I21FILE.ASM in module WIN31/CORE/KERNEL, 836 lines. Signature, definition, callers and call sites for I21FILE.ASM in the\\u2026\",\"headline\":\"I21FILE.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"I21FILE.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/i21file-asm-6380dd56\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/i21file-asm-6380dd56\",\"name\":\"I21FILE.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/I21FILE.ASM

x86 assembly file WIN31/CORE/KERNEL/I21FILE.ASM in module WIN31/CORE/KERNEL, 836 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 836 |
| Bytes | 16788 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 8 |
| Link to source | [WIN31/CORE/KERNEL/I21FILE.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/I21FILE.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [Select_Disk](/functions/win31-core-kernel/select-disk-db29dd9f) | 81 | asm proc | external (PUBLIC) |
| [Change_Dir](/functions/win31-core-kernel/change-dir-d38d90cd) | 144 | asm proc | external (PUBLIC) |
| [FileHandleCall](/functions/win31-core-kernel/filehandlecall-0ba52a31) | 198 | asm proc | external (PUBLIC) |
| [Xenix_Status](/functions/win31-core-kernel/xenix-status-d3a656e2) | 237 | asm proc | external (PUBLIC) |
| [SetCarryRet](/functions/win31-core-kernel/setcarryret-0e1ddafc) | 533 | asm label | external (global label) |
| [PathDrvDSDX](/functions/win31-core-kernel/pathdrvdsdx-022ff24c) | 651 | asm label | external (global label) |
| [SetErrorDrvDSDX](/functions/win31-core-kernel/seterrordrvdsdx-1656f4c8) | 693 | asm label | external (global label) |
| [DealWithCachedModule](/functions/win31-core-kernel/dealwithcachedmodule-d30b9fa6) | 776 | asm label | external (global label) |
