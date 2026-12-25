---
title: "2GINTERF.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/2GINTERF.ASM in module WIN31/CORE/KERNEL, 1729 lines. Signature, definition, callers and call sites for 2GINTERF.ASM in…"
keywords:
  - "2GINTERF.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/2ginterf-asm-d4458ee0"
sidebar_label: "2GINTERF.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/2GINTERF.ASM in module WIN31/CORE/KERNEL, 1729 lines. Signature, definition, callers and call sites for 2GINTERF.ASM in\\u2026\",\"headline\":\"2GINTERF.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"2GINTERF.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/2ginterf-asm-d4458ee0\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/2ginterf-asm-d4458ee0\",\"name\":\"2GINTERF.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/2GINTERF.ASM

x86 assembly file WIN31/CORE/KERNEL/2GINTERF.ASM in module WIN31/CORE/KERNEL, 1729 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 1729 |
| Bytes | 36522 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 37 |
| Link to source | [WIN31/CORE/KERNEL/2GINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GINTERF.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [gbtop](/functions/win31-core-kernel/gbtop-1e30f228) | 145 | asm proc | external (PUBLIC) |
| [GetDefOwner](/functions/win31-core-kernel/getdefowner-3184899b) | 253 | asm proc | external (PUBLIC) |
| [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-880ffab6) | 289 | asm proc | external (PUBLIC) |
| [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-50b48122) | 313 | asm proc | external (PUBLIC) |
| [DiscardTheWorld](/functions/win31-core-kernel/discardtheworld-052d16f2) | 356 | asm proc | external (PUBLIC) |
| [IsKernelCalling](/functions/win31-core-kernel/iskernelcalling-ea1c12cb) | 371 | asm proc | external (PUBLIC) |
| [IGlobalFree](/functions/win31-core-kernel/iglobalfree-e160411c) | 411 | asm proc | external (PUBLIC) |
| [GlobalFreeAll](/functions/win31-core-kernel/globalfreeall-8899d121) | 517 | asm proc | external (PUBLIC) |
| [xhandle](/functions/win31-core-kernel/xhandle-fdfc08d0) | 596 | asm proc | external (PUBLIC) |
| [GlobalHandleNorip](/functions/win31-core-kernel/globalhandlenorip-49d20a37) | 629 | asm proc | external (PUBLIC) |
| [IGlobalHandle](/functions/win31-core-kernel/iglobalhandle-b64f57aa) | 639 | asm proc | external (PUBLIC) |
| [MyLock](/functions/win31-core-kernel/mylock-4ad7b048) | 647 | asm proc | external (PUBLIC) |
| [ILockSegment](/functions/win31-core-kernel/ilocksegment-a0030dad) | 699 | asm proc | external (PUBLIC) |
| [IGlobalFix](/functions/win31-core-kernel/iglobalfix-10d8508d) | 713 | asm proc | external (PUBLIC) |
| [IUnlockSegment](/functions/win31-core-kernel/iunlocksegment-9ff1d17e) | 724 | asm proc | external (PUBLIC) |
| [IGlobalUnfix](/functions/win31-core-kernel/iglobalunfix-68372b0e) | 737 | asm proc | external (PUBLIC) |
| [IGlobalSize](/functions/win31-core-kernel/iglobalsize-3e799e71) | 748 | asm proc | external (PUBLIC) |
| [IGlobalFlags](/functions/win31-core-kernel/iglobalflags-25775fad) | 774 | asm proc | external (PUBLIC) |
| [IGlobalLock](/functions/win31-core-kernel/igloballock-9ba27c9f) | 791 | asm proc | external (PUBLIC) |
| [IGlobalUnlock](/functions/win31-core-kernel/iglobalunlock-06dac6e1) | 821 | asm proc | external (PUBLIC) |
| [IGlobalWire](/functions/win31-core-kernel/iglobalwire-2486a780) | 901 | asm proc | external (PUBLIC) |
| [IGlobalUnWire](/functions/win31-core-kernel/iglobalunwire-5528c6a6) | 1006 | asm proc | external (PUBLIC) |
| [GlobalCompact](/functions/win31-core-kernel/globalcompact-cceba647) | 1076 | asm proc | external (PUBLIC) |
| [IGlobalNotify](/functions/win31-core-kernel/iglobalnotify-5b557d08) | 1141 | asm proc | external (PUBLIC) |
| [GlobalMasterHandle](/functions/win31-core-kernel/globalmasterhandle-657d1e45) | 1156 | asm proc | external (PUBLIC) |
| [GetTaskDS](/functions/win31-core-kernel/gettaskds-63844f60) | 1195 | asm proc | external (PUBLIC) |
| [IGlobalLRUOldest](/functions/win31-core-kernel/igloballruoldest-c0089fa0) | 1210 | asm proc | external (PUBLIC) |
| [IGlobalLRUNewest](/functions/win31-core-kernel/igloballrunewest-f4af5f82) | 1221 | asm proc | external (PUBLIC) |
| [SwitchStackBack](/functions/win31-core-kernel/switchstackback-034e816f) | 1355 | asm proc | external (PUBLIC) |
| [GetFreeMemInfo](/functions/win31-core-kernel/getfreememinfo-3ac7623a) | 1387 | asm proc | external (PUBLIC) |
| [IGetFreeSpace](/functions/win31-core-kernel/igetfreespace-4b45c43f) | 1427 | asm proc | external (PUBLIC) |
| [GlobalDOSAlloc](/functions/win31-core-kernel/globaldosalloc-1a9fc72e) | 1498 | asm proc | external (PUBLIC) |
| [GlobalDOSFree](/functions/win31-core-kernel/globaldosfree-4eeb249f) | 1537 | asm proc | external (PUBLIC) |
| [GlobalAllocHuge](/functions/win31-core-kernel/globalallochuge-1836e8aa) | 1563 | asm proc | external (PUBLIC) |
| [GlobalReAllocHuge](/functions/win31-core-kernel/globalreallochuge-3cc8d1ea) | 1625 | asm proc | external (PUBLIC) |
| [GlobalFreeHuge](/functions/win31-core-kernel/globalfreehuge-d0995df5) | 1675 | asm proc | external (PUBLIC) |
| [GlobalHuge](/functions/win31-core-kernel/globalhuge-b5856bec) | 1719 | asm proc | external (PUBLIC) |

## Function-like macros

| Macro | Parameters | Line |
| --- | --- | --- |
| `CheckHeap` | (name) | 13 |
| `PROFILE` | (function) | 26 |
