---
title: "3GINTERF.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/3GINTERF.ASM in module WIN31/CORE/KERNEL, 1914 lines. Signature, definition, callers and call sites for 3GINTERF.ASM in…"
keywords:
  - "3GINTERF.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/3ginterf-asm-3b988f05"
sidebar_label: "3GINTERF.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/3GINTERF.ASM in module WIN31/CORE/KERNEL, 1914 lines. Signature, definition, callers and call sites for 3GINTERF.ASM in\\u2026\",\"headline\":\"3GINTERF.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"3GINTERF.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/3ginterf-asm-3b988f05\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/3ginterf-asm-3b988f05\",\"name\":\"3GINTERF.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/3GINTERF.ASM

x86 assembly file WIN31/CORE/KERNEL/3GINTERF.ASM in module WIN31/CORE/KERNEL, 1914 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 1914 |
| Bytes | 41778 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 39 |
| Link to source | [WIN31/CORE/KERNEL/3GINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GINTERF.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [CheckMem](/functions/win31-core-kernel/checkmem-5880fa20) | 98 | asm proc | external (PUBLIC) |
| [GetDefOwner](/functions/win31-core-kernel/getdefowner-c5e68a59) | 114 | asm proc | external (PUBLIC) |
| [gbtop](/functions/win31-core-kernel/gbtop-7fd759de) | 166 | asm proc | external (PUBLIC) |
| [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-1ce79cd8) | 295 | asm proc | external (PUBLIC) |
| [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-3fd8465f) | 334 | asm proc | external (PUBLIC) |
| [DiscardTheWorld](/functions/win31-core-kernel/discardtheworld-a0f4b410) | 377 | asm proc | external (PUBLIC) |
| [IsKernelCalling](/functions/win31-core-kernel/iskernelcalling-ab6ae873) | 390 | asm proc | external (PUBLIC) |
| [IGlobalFree](/functions/win31-core-kernel/iglobalfree-d5bf0f50) | 434 | asm proc | external (PUBLIC) |
| [GlobalFreeAll](/functions/win31-core-kernel/globalfreeall-9df1f0e0) | 532 | asm proc | external (PUBLIC) |
| [xhandle](/functions/win31-core-kernel/xhandle-fa2015e1) | 608 | asm proc | external (PUBLIC) |
| [GlobalHandleNorip](/functions/win31-core-kernel/globalhandlenorip-0e2e8496) | 643 | asm proc | external (PUBLIC) |
| [IGlobalHandle](/functions/win31-core-kernel/iglobalhandle-6d0ed2ee) | 656 | asm proc | external (PUBLIC) |
| [MyLock](/functions/win31-core-kernel/mylock-1cf8d8f3) | 664 | asm proc | external (PUBLIC) |
| [ILockSegment](/functions/win31-core-kernel/ilocksegment-476185f7) | 717 | asm proc | external (PUBLIC) |
| [IGlobalFix](/functions/win31-core-kernel/iglobalfix-ece75b94) | 729 | asm proc | external (PUBLIC) |
| [IUnlockSegment](/functions/win31-core-kernel/iunlocksegment-039ba09c) | 739 | asm proc | external (PUBLIC) |
| [IGlobalUnfix](/functions/win31-core-kernel/iglobalunfix-2fcb9ae5) | 750 | asm proc | external (PUBLIC) |
| [IGlobalSize](/functions/win31-core-kernel/iglobalsize-3031f4a8) | 759 | asm proc | external (PUBLIC) |
| [IGlobalFlags](/functions/win31-core-kernel/iglobalflags-ed7d2a57) | 787 | asm proc | external (PUBLIC) |
| [IGlobalLock](/functions/win31-core-kernel/igloballock-70b2a3f7) | 807 | asm proc | external (PUBLIC) |
| [IGlobalLock](/functions/win31-core-kernel/igloballock-e32d7d27) | 837 | asm proc | external (PUBLIC) |
| [IGlobalUnlock](/functions/win31-core-kernel/iglobalunlock-20bedc78) | 878 | asm proc | external (PUBLIC) |
| [IGlobalWire](/functions/win31-core-kernel/iglobalwire-daa6fd39) | 974 | asm proc | external (PUBLIC) |
| [gwire](/functions/win31-core-kernel/gwire-da64450f) | 1011 | asm proc | external (PUBLIC) |
| [IGlobalUnWire](/functions/win31-core-kernel/iglobalunwire-57a27bf7) | 1086 | asm proc | external (PUBLIC) |
| [GlobalCompact](/functions/win31-core-kernel/globalcompact-95506ad2) | 1162 | asm proc | external (PUBLIC) |
| [IGlobalNotify](/functions/win31-core-kernel/iglobalnotify-89a1e3f8) | 1248 | asm proc | external (PUBLIC) |
| [GlobalMasterHandle](/functions/win31-core-kernel/globalmasterhandle-baef94e8) | 1262 | asm proc | external (PUBLIC) |
| [GetTaskDS](/functions/win31-core-kernel/gettaskds-0d42cee6) | 1301 | asm proc | external (PUBLIC) |
| [IGlobalLRUOldest](/functions/win31-core-kernel/igloballruoldest-ff01ca4a) | 1316 | asm proc | external (PUBLIC) |
| [IGlobalLRUNewest](/functions/win31-core-kernel/igloballrunewest-fa291ee5) | 1327 | asm proc | external (PUBLIC) |
| [SwitchStackBack](/functions/win31-core-kernel/switchstackback-424f8619) | 1462 | asm proc | external (PUBLIC) |
| [GetFreeMemInfo](/functions/win31-core-kernel/getfreememinfo-fe31c196) | 1520 | asm proc | external (PUBLIC) |
| [IGetFreeSpace](/functions/win31-core-kernel/igetfreespace-06a638b2) | 1572 | asm proc | external (PUBLIC) |
| [GetDPMIFreeSpace](/functions/win31-core-kernel/getdpmifreespace-dcada56f) | 1652 | asm proc | external (PUBLIC) |
| [GlobalDOSAlloc](/functions/win31-core-kernel/globaldosalloc-c03e2c1e) | 1745 | asm proc | external (PUBLIC) |
| [GlobalDOSFree](/functions/win31-core-kernel/globaldosfree-0a27cf75) | 1784 | asm proc | external (PUBLIC) |
| [IGlobalPageLock](/functions/win31-core-kernel/iglobalpagelock-150d688b) | 1810 | asm proc | external (PUBLIC) |
| [IGlobalPageUnlock](/functions/win31-core-kernel/iglobalpageunlock-f9b741cf) | 1872 | asm proc | external (PUBLIC) |

## Function-like macros

| Macro | Parameters | Line |
| --- | --- | --- |
| `CheckHeap` | (name) | 13 |
